#include "pxt.h"
#include "nrf.h"

namespace callitx {

    static bool initialized = false;
    static bool running = false;
    static uint32_t diagnosticPin = 0;
    static uint32_t previousVector = 0;
    static uint32_t previousPriority = 0;
    static bool irqInstalled = false;
    static volatile uint32_t countA = 0;
    static volatile uint32_t countB = 0;

    static const uint32_t IRQ_MASK =
        PWM_INTENSET_SEQEND0_Msk | PWM_INTENSET_SEQEND1_Msk;

    static void diagnosticWrite(bool high) {
        NRF_GPIO_Type *port = (diagnosticPin & 32u) ? NRF_P1 : NRF_P0;
        uint32_t mask = 1u << (diagnosticPin & 31u);
        if (high) port->OUTSET = mask;
        else port->OUTCLR = mask;
    }

    // V0.0.15: isolated copy benchmark, never writes DMA memory.
    static const unsigned COPY_WORDS = 270;
    alignas(4) static volatile uint16_t copySource[COPY_WORDS];
    alignas(4) static volatile uint16_t copyTarget[COPY_WORDS];
    static volatile uint32_t lastCopyCycles = 0;
    static volatile uint32_t maxCopyCycles = 0;
    static bool dwtReady = false;

    static bool prepareDwt() {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        if (DWT->CTRL & (1u << 25)) return false; // NOCYCCNT
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
        __DSB();
        __ISB();
        uint32_t before = DWT->CYCCNT;
        for (volatile unsigned i = 0; i < 32; ++i) { __NOP(); }
        return DWT->CYCCNT != before;
    }

    static void benchmarkCopy() {
        diagnosticWrite(true);
        uint32_t start = DWT->CYCCNT;
        for (unsigned i = 0; i < COPY_WORDS; ++i)
            copyTarget[i] = copySource[i];
        __DMB();
        uint32_t elapsed = DWT->CYCCNT - start;
        diagnosticWrite(false);
        lastCopyCycles = elapsed;
        if (elapsed > maxCopyCycles) maxCopyCycles = elapsed;
    }

    static void pwmHandler() {
        if (NRF_PWM3->EVENTS_SEQEND[0]) {
            NRF_PWM3->EVENTS_SEQEND[0] = 0;
            (void)NRF_PWM3->EVENTS_SEQEND[0];
            ++countA;
            benchmarkCopy();
        }
        if (NRF_PWM3->EVENTS_SEQEND[1]) {
            NRF_PWM3->EVENTS_SEQEND[1] = 0;
            (void)NRF_PWM3->EVENTS_SEQEND[1];
            ++countB;
            benchmarkCopy();
        }
        __DSB();
    }

    static bool installDiagnosticIRQ() {
        // Do not take over an already enabled interrupt.
        if (NVIC_GetEnableIRQ(PWM3_IRQn) || NRF_PWM3->INTENSET)
            return false;

        // Cortex-M4 vector table must be in writable RAM.
        uint32_t table = SCB->VTOR;
        if (table < 0x20000000u || table > 0x2001FE00u)
            return false;

        previousVector = NVIC_GetVector(PWM3_IRQn);
        previousPriority = NVIC_GetPriority(PWM3_IRQn);
        NVIC_SetVector(PWM3_IRQn, (uint32_t)pwmHandler);
        NVIC_SetPriority(PWM3_IRQn, 6);
        countA = countB = 0;
        diagnosticWrite(false);
        NVIC_ClearPendingIRQ(PWM3_IRQn);
        NRF_PWM3->INTENSET = IRQ_MASK;
        irqInstalled = true;
        NVIC_EnableIRQ(PWM3_IRQn);
        return true;
    }

    static void removeDiagnosticIRQ() {
        if (!irqInstalled) return;
        NVIC_DisableIRQ(PWM3_IRQn);
        NRF_PWM3->INTENCLR = IRQ_MASK;
        NRF_PWM3->EVENTS_SEQEND[0] = 0;
        NRF_PWM3->EVENTS_SEQEND[1] = 0;
        __DSB();
        NVIC_ClearPendingIRQ(PWM3_IRQn);
        NVIC_SetVector(PWM3_IRQn, previousVector);
        NVIC_SetPriority(PWM3_IRQn, previousPriority);
        diagnosticWrite(false);
        irqInstalled = false;
    }

    static const uint16_t HIGH_BIT = 0x8028;
    static const uint16_t LOW_BIT  = 0x8000;

    static const int CHANNEL_COUNT = 16;
    static const int PAYLOAD_LENGTH = 22;
    static const int FRAME_LENGTH = 27;
    static const int SEQUENCE_LENGTH = 1600;

    static const int CHANNEL_MIN = 172;
    static const int CHANNEL_MAX = 1811;

    // Initial values for offline testing only
    static uint16_t channels[CHANNEL_COUNT] = {
        992, 992, 172, 992,
        1811, 172, 1811, 172,
        300, 400, 500, 600,
        700, 800, 900, 1000
    };

    static uint8_t frame[FRAME_LENGTH];

    // Independent EasyDMA buffers
    alignas(4) static uint16_t sequenceA[SEQUENCE_LENGTH];
    alignas(4) static uint16_t sequenceB[SEQUENCE_LENGTH];

    // CRC8 DVB-S2
    static uint8_t crc8(const uint8_t *data, int length) {

        uint8_t crc = 0;

        for (int i = 0; i < length; i++) {

            crc ^= data[i];

            for (int bit = 0; bit < 8; bit++) {

                if (crc & 0x80) {
                    crc = (crc << 1) ^ 0xD5;
                } else {
                    crc <<= 1;
                }
            }
        }

        return crc;
    }

    // Pack 16 channels into 22 bytes
    static void packChannels(uint8_t *payload) {

        for (int i = 0; i < PAYLOAD_LENGTH; i++) {
            payload[i] = 0;
        }

        int bitPosition = 0;

        for (int ch = 0; ch < CHANNEL_COUNT; ch++) {

            uint16_t value = channels[ch] & 0x07FF;

            for (int bit = 0; bit < 11; bit++) {

                if (value & (1 << bit)) {

                    int byteIndex = bitPosition / 8;
                    int bitIndex = bitPosition % 8;

                    payload[byteIndex] |= (1 << bitIndex);
                }

                bitPosition++;
            }
        }
    }

    // Build CRSF test frame
    static void buildFrame() {

        frame[0] = 0xEE;
        frame[1] = 0x19;
        frame[2] = 0x16;

        packChannels(&frame[3]);

        frame[25] = 0x02;

        frame[26] = crc8(&frame[2], 24);
    }

    // Encode inverted UART into selected buffer
    static void buildSequence(uint16_t *buffer) {

        buildFrame();

        int pos = 0;

        for (int i = 0; i < FRAME_LENGTH; i++) {

            uint8_t value = frame[i];

            buffer[pos++] = HIGH_BIT;

            for (int bit = 0; bit < 8; bit++) {

                if (value & (1 << bit)) {
                    buffer[pos++] = LOW_BIT;
                } else {
                    buffer[pos++] = HIGH_BIT;
                }
            }

            buffer[pos++] = LOW_BIT;
        }

        while (pos < SEQUENCE_LENGTH) {
            buffer[pos++] = LOW_BIT;
        }
    }

    // Prepare two different test frames.
    // Only call while PWM is stopped.
    static void prepareTestBuffers() {

        uint16_t savedRoll = channels[0];

        channels[0] = CHANNEL_MIN;
        buildSequence(sequenceA);

        channels[0] = CHANNEL_MAX;
        buildSequence(sequenceB);

        channels[0] = savedRoll;

        __DMB();
    }

    // Configure independent DMA pointers
    static void configureBuffers() {

        NRF_PWM3->SEQ[0].PTR = (uint32_t)sequenceA;
        NRF_PWM3->SEQ[0].CNT = SEQUENCE_LENGTH;
        NRF_PWM3->SEQ[0].REFRESH = 0;
        NRF_PWM3->SEQ[0].ENDDELAY = 0;

        NRF_PWM3->SEQ[1].PTR = (uint32_t)sequenceB;
        NRF_PWM3->SEQ[1].CNT = SEQUENCE_LENGTH;
        NRF_PWM3->SEQ[1].REFRESH = 0;
        NRF_PWM3->SEQ[1].ENDDELAY = 0;
    }

    // Clear PWM events
    static void clearEvents() {

        NRF_PWM3->EVENTS_STOPPED = 0;

        NRF_PWM3->EVENTS_SEQSTARTED[0] = 0;
        NRF_PWM3->EVENTS_SEQSTARTED[1] = 0;

        NRF_PWM3->EVENTS_SEQEND[0] = 0;
        NRF_PWM3->EVENTS_SEQEND[1] = 0;

        NRF_PWM3->EVENTS_LOOPSDONE = 0;
    }

    // Stop PWM with bounded polling
    static bool pauseOutput() {

        NRF_PWM3->SHORTS = 0;

        if (!running) {
            return true;
        }

        NRF_PWM3->EVENTS_STOPPED = 0;
        NRF_PWM3->TASKS_STOP = 1;

        for (uint32_t i = 0; i < 1000000; i++) {

            if (NRF_PWM3->EVENTS_STOPPED) {

                running = false;
                return true;
            }
        }

        // Do not modify DMA buffers if stopping failed.
        return false;
    }

    //%
    void init() {

        if (initialized) return;

        prepareTestBuffers();

        auto diag = pxt::getPin(101);
        diag->setDigitalValue(0);
        diagnosticPin = diag->name;

        auto pin = pxt::getPin(100);
        pin->setDigitalValue(0);

        NRF_PWM3->ENABLE = 0;
        NRF_PWM3->SHORTS = 0;

        NRF_PWM3->PSEL.OUT[0] = pin->name;
        NRF_PWM3->PSEL.OUT[1] = 0xFFFFFFFF;
        NRF_PWM3->PSEL.OUT[2] = 0xFFFFFFFF;
        NRF_PWM3->PSEL.OUT[3] = 0xFFFFFFFF;

        NRF_PWM3->MODE = 0;
        NRF_PWM3->PRESCALER = 0;
        NRF_PWM3->COUNTERTOP = 40;
        NRF_PWM3->DECODER = 0;

        // One loop consists of SEQ[0] and SEQ[1].
        NRF_PWM3->LOOP = 1;

        configureBuffers();
        clearEvents();

        // Restart SEQ[0] after the complete loop.
        NRF_PWM3->SHORTS =
            PWM_SHORTS_LOOPSDONE_SEQSTART0_Msk;

        NRF_PWM3->ENABLE = 1;

        initialized = true;
    }

    //%
    void sendTest() {

        if (!initialized) init();
        if (running) return;

        clearEvents();

        NRF_PWM3->SHORTS =
            PWM_SHORTS_LOOPSDONE_SEQSTART0_Msk;

        // Initialize isolated benchmark data before enabling the IRQ.
        for (unsigned i = 0; i < COPY_WORDS; ++i)
            copySource[i] = sequenceA[i];
        lastCopyCycles = maxCopyCycles = 0;
        dwtReady = prepareDwt();
        if (!dwtReady) return;

        // If IRQ registration is unavailable, do not start this test.
        if (!installDiagnosticIRQ()) return;

        __DMB();

        NRF_PWM3->TASKS_SEQSTART[0] = 1;

        running = true;
    }

    //%
    void stop() {

        if (!initialized) return;

        removeDiagnosticIRQ();

        if (!pauseOutput()) {
            return;
        }

        NRF_PWM3->ENABLE = 0;
        NRF_PWM3->PSEL.OUT[0] = 0xFFFFFFFF;

        pxt::getPin(100)->setDigitalValue(0);

        running = false;
        initialized = false;
    }

    //%
    void setChannel(int channel, int value) {

        if (channel < 0 || channel >= CHANNEL_COUNT) {
            return;
        }

        if (value < CHANNEL_MIN) {
            value = CHANNEL_MIN;
        }

        if (value > CHANNEL_MAX) {
            value = CHANNEL_MAX;
        }

        channels[channel] = (uint16_t)value;
    }

    //%
    int getChannel(int channel) {

        if (channel < 0 || channel >= CHANNEL_COUNT) {
            return 0;
        }

        return channels[channel];
    }

    //%
    void updateChannels() {

        if (!initialized) {
            init();
            return;
        }

        // V0.0.15: no DMA modifications during playback.
        if (running) {
            return;
        }

        prepareTestBuffers();
    }
}

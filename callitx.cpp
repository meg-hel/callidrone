#include "pxt.h"
#include "nrf.h"
#include "nrf_sdm.h"
#include "nrf_soc.h"
#include "nrf_nvic.h"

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
        PWM_INTENSET_SEQSTARTED0_Msk | PWM_INTENSET_SEQSTARTED1_Msk;

    static void diagnosticWrite(bool high) {
        NRF_GPIO_Type *port = (diagnosticPin & 32u) ? NRF_P1 : NRF_P0;
        uint32_t mask = 1u << (diagnosticPin & 31u);
        if (high) port->OUTSET = mask;
        else port->OUTCLR = mask;
    }

    // V0.0.16: immutable DMA buffers, pointer-switch test only.
    static void advancePointer(unsigned slot);

    // V0.0.22: experimental RTC2 interval diagnostics.
    static bool rtcOwned = false;
    static bool lifecycleBusy = false;
    static uint32_t rtcSavedPrescaler = 0;
    static bool rtcHavePrevious = false;
    static uint32_t rtcPrevious = 0;
    static volatile uint32_t rtcStats[7] = {};
    int getRTC2Status();

    static bool startRTC() {
        if (rtcOwned || getRTC2Status() != 0) return false;
        // Conservative lab-only check, not an ownership allocator.
        if (NRF_RTC2->COUNTER != 0 || NRF_RTC2->EVENTS_TICK ||
            NRF_RTC2->EVENTS_OVRFLW) return false;
        for (unsigned i = 0; i < 4; ++i)
            if (NRF_RTC2->CC[i] || NRF_RTC2->EVENTS_COMPARE[i]) return false;
        rtcSavedPrescaler = NRF_RTC2->PRESCALER;
        for (unsigned i = 0; i < 7; ++i) rtcStats[i] = 0;
        rtcHavePrevious = false;
        NRF_RTC2->PRESCALER = 0;
        NRF_RTC2->TASKS_CLEAR = 1;
        NRF_RTC2->TASKS_START = 1;
        rtcOwned = true;
        return true;
    }

    static void stopRTC() {
        if (!rtcOwned) return;
        NRF_RTC2->TASKS_STOP = 1;
        // Allow the asynchronous LFCLK task to complete.
        pxt::sleep_ms(2);
        NRF_RTC2->TASKS_CLEAR = 1;
        pxt::sleep_ms(2);
        NRF_RTC2->PRESCALER = rtcSavedPrescaler;
        NRF_RTC2->EVENTS_TICK = 0;
        NRF_RTC2->EVENTS_OVRFLW = 0;
        for (unsigned i = 0; i < 4; ++i)
            NRF_RTC2->EVENTS_COMPARE[i] = 0;
        rtcOwned = false;
    }

    static void pwmHandler() {
        uint32_t now = NRF_RTC2->COUNTER;
        bool dual = NRF_PWM3->EVENTS_SEQSTARTED[0] &&
                    NRF_PWM3->EVENTS_SEQSTARTED[1];
        bool handled = false;
        for (unsigned slot = 0; slot < 2; ++slot) {
            if (NRF_PWM3->EVENTS_SEQSTARTED[slot]) {
                NRF_PWM3->EVENTS_SEQSTARTED[slot] = 0;
                (void)NRF_PWM3->EVENTS_SEQSTARTED[slot];
                diagnosticWrite(true);
                advancePointer(slot);
                __DSB();
                diagnosticWrite(false);
                handled = true;
            }
        }
        if (handled && rtcOwned) {
            if (dual) ++rtcStats[6];
            if (rtcHavePrevious) {
                uint32_t elapsed = (now - rtcPrevious) & 0x00FFFFFFu;
                rtcStats[0] = elapsed;
                if (!rtcStats[3] || elapsed < rtcStats[1]) rtcStats[1] = elapsed;
                if (elapsed > rtcStats[2]) rtcStats[2] = elapsed;
                ++rtcStats[3];
                if (elapsed >= 152) ++rtcStats[4];
                if (elapsed < 96) ++rtcStats[5];
            }
            rtcPrevious = now;
            rtcHavePrevious = true;
        }
        __DSB();
    }

    //%
    int getRTC2Measurement(int metric) {
        if (metric < 0 || metric > 6) return -1;
        return (int)rtcStats[metric];
    }

    // V0.0.21: use the S113 NVIC API for interrupt configuration.
    static bool irqFault = false;

    static bool removeDiagnosticIRQ() {
        if (!irqInstalled) return !irqFault;
        NRF_PWM3->INTENCLR = IRQ_MASK;
        NRF_PWM3->EVENTS_SEQSTARTED[0] = 0;
        NRF_PWM3->EVENTS_SEQSTARTED[1] = 0;
        __DSB();
        if (sd_nvic_DisableIRQ(PWM3_IRQn) != NRF_SUCCESS ||
            sd_nvic_ClearPendingIRQ(PWM3_IRQn) != NRF_SUCCESS) {
            irqFault = true;
            return false;
        }
        NVIC_SetVector(PWM3_IRQn, previousVector);
        __DSB();
        __ISB();
        if (sd_nvic_SetPriority(PWM3_IRQn, previousPriority) != NRF_SUCCESS) {
            irqFault = true;
            return false;
        }
        diagnosticWrite(false);
        irqInstalled = false;
        return !irqFault;
    }

    static bool installDiagnosticIRQ() {
        if (irqFault || irqInstalled) return false;
        uint8_t enabled = 0;
        if (sd_softdevice_is_enabled(&enabled) != NRF_SUCCESS || !enabled)
            return false;
        if (NVIC_GetEnableIRQ(PWM3_IRQn) || NRF_PWM3->INTENSET)
            return false;
        uint32_t pending = 0;
        if (sd_nvic_GetPendingIRQ(PWM3_IRQn, &pending) != NRF_SUCCESS || pending)
            return false;
        uint32_t table = SCB->VTOR;
        if (table < 0x20000000u || table > 0x2001FE00u)
            return false;
        previousVector = NVIC_GetVector(PWM3_IRQn);
        if (sd_nvic_GetPriority(PWM3_IRQn, &previousPriority) != NRF_SUCCESS)
            return false;
        // A reset priority (0) may not be restorable through S113.
        // In that case retain the legal application priority 6 on teardown.
        if (previousPriority == 0 || previousPriority == 1 || previousPriority == 4)
            previousPriority = 6;
        if (sd_nvic_SetPriority(PWM3_IRQn, 6) != NRF_SUCCESS)
            return false;
        NVIC_SetVector(PWM3_IRQn, (uint32_t)pwmHandler);
        __DSB();
        __ISB();
        irqInstalled = true;
        countA = countB = 0;
        diagnosticWrite(false);
        if (sd_nvic_ClearPendingIRQ(PWM3_IRQn) != NRF_SUCCESS) {
            removeDiagnosticIRQ();
            return false;
        }
        NRF_PWM3->INTENSET = IRQ_MASK;
        if (sd_nvic_EnableIRQ(PWM3_IRQn) != NRF_SUCCESS) {
            removeDiagnosticIRQ();
            return false;
        }
        return true;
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
    alignas(4) static uint16_t sequenceC[SEQUENCE_LENGTH];
    static uint16_t * const sequences[3] = {sequenceA, sequenceB, sequenceC};
    static unsigned nextIndex[2] = {0, 1};

    static void advancePointer(unsigned slot) {
        // Each slot advances by two positions: A,C,B or B,A,C.
        // Late/coalesced events may change the observed order, but all
        // possible pointers refer to complete, immutable test sequences.
        nextIndex[slot] = (nextIndex[slot] + 2u) % 3u;
        NRF_PWM3->SEQ[slot].PTR = (uint32_t)sequences[nextIndex[slot]];
        if (slot == 0) ++countA;
        else ++countB;
    }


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

    // Prepare three different test frames.
    // Only call while PWM is stopped.
    static void prepareTestBuffers() {

        uint16_t savedRoll = channels[0];

        channels[0] = CHANNEL_MIN;
        buildSequence(sequenceA);

        channels[0] = 992;
        buildSequence(sequenceB);

        channels[0] = CHANNEL_MAX;
        buildSequence(sequenceC);

        channels[0] = savedRoll;

        __DMB();
    }

    // Configure independent DMA pointers
    static void configureBuffers() {
        nextIndex[0] = 0;
        nextIndex[1] = 1;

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

        if (initialized || irqFault || lifecycleBusy) return;
        if (NRF_PWM3->ENABLE || NRF_PWM3->INTENSET || NVIC_GetEnableIRQ(PWM3_IRQn)) return;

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
        if (!initialized || running || irqFault || lifecycleBusy) return;
        lifecycleBusy = true;

        clearEvents();

        NRF_PWM3->SHORTS =
            PWM_SHORTS_LOOPSDONE_SEQSTART0_Msk;

        configureBuffers();

        // If IRQ registration is unavailable, do not start this test.
        if (!startRTC()) { lifecycleBusy = false; return; }
        if (!installDiagnosticIRQ()) {
            stopRTC();
            lifecycleBusy = false;
            return;
        }

        __DMB();

        NRF_PWM3->TASKS_SEQSTART[0] = 1;

        running = true;
        lifecycleBusy = false;
    }

    //%
    void stop() {

        if (!initialized || lifecycleBusy) return;
        lifecycleBusy = true;

        bool irqOK = removeDiagnosticIRQ();

        if (!pauseOutput()) {
            irqFault = true;
            lifecycleBusy = false;
            return;
        }

        stopRTC();
        NRF_PWM3->ENABLE = 0;
        NRF_PWM3->PSEL.OUT[0] = 0xFFFFFFFF;

        pxt::getPin(100)->setDigitalValue(0);

        running = false;
        initialized = false;
        if (!irqOK) irqFault = true;
        lifecycleBusy = false;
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
        if (lifecycleBusy) return;

        if (!initialized) {
            init();
            return;
        }

        // V0.0.16: no DMA modifications during playback.
        if (running) {
            return;
        }

        prepareTestBuffers();
    }
    // V0.0.17: read-only SoftDevice diagnostic.
    //%
    int getSoftDeviceStatus() {
        uint8_t enabled = 0;
        uint32_t result = sd_softdevice_is_enabled(&enabled);
        if (result != 0) return -1;
        return enabled ? 1 : 0;
    }

    // V0.0.18: read-only RTC2 resource diagnostic.
    //%
    int getRTC2Status() {
        int status = 0;
        uint32_t counterBefore = NRF_RTC2->COUNTER;

        pxt::sleep_ms(100);

        uint32_t counterAfter = NRF_RTC2->COUNTER;

        if (counterBefore != counterAfter) status |= 1;
        if (NRF_RTC2->INTENSET != 0) status |= 2;
        if (NRF_RTC2->EVTENSET != 0) status |= 4;
        if (NVIC_GetEnableIRQ(RTC2_IRQn)) status |= 8;
        uint32_t pending = 0;
        if (sd_nvic_GetPendingIRQ(RTC2_IRQn, &pending) != NRF_SUCCESS) return -1;
        if (pending) status |= 16;

        return status;
    }

    // V0.0.19: read-only PPI resource diagnostic.
    //%
    int getPPIStatus(int channel) {
        if (channel < 0 || channel > 31) {
            return -1;
        }

        if (getSoftDeviceStatus() != 1) {
            return -1;
        }

        uint32_t enabledChannels = 0;
        uint32_t result = sd_ppi_channel_enable_get(&enabledChannels);
        if (result != NRF_SUCCESS) {
            return -1;
        }

        uint32_t mask = 1UL << channel;
        int status = 0;

        if (mask & NRF_SOC_SD_PPI_CHANNELS_SD_ENABLED_MSK) {
            status |= 1;
        }

        // Known CODAL reservations (provisional).
        if (channel <= 7) {
            status |= 2;
        }

        if (enabledChannels & mask) {
            status |= 4;
        }

        return status;
    }

    // V0.0.20: read-only PPI group diagnostic.
    //%
    int getPPIGroupStatus(int group) {
        if (group < 0 || group > 5) {
            return -1;
        }

        if (getSoftDeviceStatus() != 1) {
            return -1;
        }

        uint32_t mask = 1UL << group;
        if (mask & NRF_SOC_SD_PPI_GROUPS_SD_ENABLED_MSK) {
            return -2;
        }

        uint32_t channels = 0;
        uint32_t result = sd_ppi_group_get(group, &channels);
        if (result != NRF_SUCCESS) {
            return -1;
        }

        return (int)channels;
    }

}

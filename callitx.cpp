#include "pxt.h"
#include "nrf.h"

namespace callitx {

    static bool initialized = false;
    static bool running = false;

    static const uint16_t HIGH_BIT = 0x8028;
    static const uint16_t LOW_BIT  = 0x8000;

    static const int CHANNEL_COUNT = 16;
    static const int PAYLOAD_LENGTH = 22;
    static const int FRAME_LENGTH = 27;
    static const int SEQUENCE_LENGTH = 1600;

    // Synthetic channel values for logic analyzer only
    static uint16_t channels[CHANNEL_COUNT] = {
        992, 992, 172, 992,
        1811, 172, 1811, 172,
        300, 400, 500, 600,
        700, 800, 900, 1000
    };

    static uint8_t frame[FRAME_LENGTH];

    alignas(4) static uint16_t sequence[SEQUENCE_LENGTH];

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

        // Encode all 16 channels
        packChannels(&frame[3]);

        // CH5 arming mode
        frame[25] = 0x02;

        // CRC over type, payload and status
        frame[26] = crc8(&frame[2], 24);
    }

    // Encode inverted UART
    static void buildSequence() {

        buildFrame();

        int pos = 0;

        for (int i = 0; i < FRAME_LENGTH; i++) {

            uint8_t value = frame[i];

            // Start bit
            sequence[pos++] = HIGH_BIT;

            // Data bits, LSB first
            for (int bit = 0; bit < 8; bit++) {

                if (value & (1 << bit)) {
                    sequence[pos++] = LOW_BIT;
                } else {
                    sequence[pos++] = HIGH_BIT;
                }
            }

            // Stop bit
            sequence[pos++] = LOW_BIT;
        }

        // Fill remaining interval with idle LOW
        while (pos < SEQUENCE_LENGTH) {
            sequence[pos++] = LOW_BIT;
        }
    }

    //%
    void init() {

        if (initialized) return;

        buildSequence();

        auto pin = pxt::getPin(100);
        pin->setDigitalValue(0);

        NRF_PWM3->ENABLE = 0;

        NRF_PWM3->PSEL.OUT[0] = pin->name;
        NRF_PWM3->PSEL.OUT[1] = 0xFFFFFFFF;
        NRF_PWM3->PSEL.OUT[2] = 0xFFFFFFFF;
        NRF_PWM3->PSEL.OUT[3] = 0xFFFFFFFF;

        NRF_PWM3->MODE = 0;
        NRF_PWM3->PRESCALER = 0;
        NRF_PWM3->COUNTERTOP = 40;
        NRF_PWM3->DECODER = 0;
        NRF_PWM3->LOOP = 1;

        NRF_PWM3->SEQ[0].PTR = (uint32_t)sequence;
        NRF_PWM3->SEQ[0].CNT = SEQUENCE_LENGTH;
        NRF_PWM3->SEQ[0].REFRESH = 0;
        NRF_PWM3->SEQ[0].ENDDELAY = 0;

        NRF_PWM3->SEQ[1].PTR = (uint32_t)sequence;
        NRF_PWM3->SEQ[1].CNT = SEQUENCE_LENGTH;
        NRF_PWM3->SEQ[1].REFRESH = 0;
        NRF_PWM3->SEQ[1].ENDDELAY = 0;

        NRF_PWM3->SHORTS =
            PWM_SHORTS_LOOPSDONE_SEQSTART0_Msk;

        NRF_PWM3->ENABLE = 1;

        initialized = true;
    }

    //%
    void sendTest() {

        if (!initialized) init();
        if (running) return;

        NRF_PWM3->TASKS_SEQSTART[0] = 1;

        running = true;
    }

    //%
    void stop() {

        if (!initialized) return;

        NRF_PWM3->SHORTS = 0;

        if (running) {

            NRF_PWM3->EVENTS_STOPPED = 0;
            NRF_PWM3->TASKS_STOP = 1;

            while (!NRF_PWM3->EVENTS_STOPPED) {}
        }

        NRF_PWM3->ENABLE = 0;
        NRF_PWM3->PSEL.OUT[0] = 0xFFFFFFFF;

        pxt::getPin(100)->setDigitalValue(0);

        running = false;
        initialized = false;
    }
}

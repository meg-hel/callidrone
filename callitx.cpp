#include "pxt.h"
#include "nrf.h"

namespace callitx {

    static bool initialized = false;
    static bool running = false;

    static const uint16_t HIGH_BIT = 0x8028;
    static const uint16_t LOW_BIT  = 0x8000;

    static uint8_t testData[] = {
        0x31, 0x32, 0x33,
        0x34, 0x35, 0x36,
        0x37, 0x38, 0x39,
        0x00
    };

    static const int SEQUENCE_LENGTH = 110;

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

    static void buildSequence() {

        // Calculate CRC8 of the first nine bytes
        testData[9] = crc8(testData, 9);

        int pos = 0;

        for (unsigned int i = 0; i < sizeof(testData); i++) {

            uint8_t value = testData[i];

            // Inverted start bit
            sequence[pos++] = HIGH_BIT;

            // 8 data bits, LSB first
            for (int bit = 0; bit < 8; bit++) {

                if (value & (1 << bit)) {
                    sequence[pos++] = LOW_BIT;
                } else {
                    sequence[pos++] = HIGH_BIT;
                }
            }

            // Inverted stop bit
            sequence[pos++] = LOW_BIT;
        }

        // Idle LOW: 25 us
        for (int i = 0; i < 10; i++) {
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

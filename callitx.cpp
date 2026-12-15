#include "pxt.h"
#include "nrf.h"

namespace callitx {

    static bool initialized = false;
    static bool running = false;

    // Inverted UART: 0x55, 8N1
    // 16 MHz / 40 = 400000 baud

    alignas(4) static uint16_t sequence[10] = {
        0x8028, // Start
        0x8000, // D0
        0x8028, // D1
        0x8000, // D2
        0x8028, // D3
        0x8000, // D4
        0x8028, // D5
        0x8000, // D6
        0x8028, // D7
        0x8000  // Stop
    };

    //%
    void stop() {

        if (running) {

            NRF_PWM3->SHORTS = 0;
            NRF_PWM3->EVENTS_STOPPED = 0;
            NRF_PWM3->TASKS_STOP = 1;

            // Bounded wait
            for (int i = 0; i < 100000; i++) {
                if (NRF_PWM3->EVENTS_STOPPED)
                    break;
            }
        }

        NRF_PWM3->ENABLE = 0;
        NRF_PWM3->PSEL.OUT[0] = 0xFFFFFFFF;

        pxt::getPin(100)->setDigitalValue(0);

        running = false;
        initialized = false;
    }

    //%
    void init() {

        if (initialized)
            return;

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
        NRF_PWM3->SEQ[0].CNT = 10;
        NRF_PWM3->SEQ[0].REFRESH = 0;
        NRF_PWM3->SEQ[0].ENDDELAY = 0;

        NRF_PWM3->SEQ[1].PTR = (uint32_t)sequence;
        NRF_PWM3->SEQ[1].CNT = 10;
        NRF_PWM3->SEQ[1].REFRESH = 0;
        NRF_PWM3->SEQ[1].ENDDELAY = 0;

        NRF_PWM3->SHORTS =
            PWM_SHORTS_LOOPSDONE_SEQSTART0_Msk;

        NRF_PWM3->ENABLE = 1;

        initialized = true;
    }

    //%
    void sendTest() {

        if (running)
            return;

        if (!initialized)
            init();

        NRF_PWM3->TASKS_SEQSTART[0] = 1;

        running = true;
    }
}

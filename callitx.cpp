#include "pxt.h"
#include "nrf.h"

namespace callitx {

    alignas(4) static uint16_t sequence[10] = {
        40, // Start HIGH
         0, // D0 LOW
        40, // D1 HIGH
         0, // D2 LOW
        40, // D3 HIGH
         0, // D4 LOW
        40, // D5 HIGH
         0, // D6 LOW
        40, // D7 HIGH
         0  // Stop LOW
    };

    //%
    void init() {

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

        NRF_PWM3->LOOP = 0;
        NRF_PWM3->SHORTS = 0;

        NRF_PWM3->SEQ[0].PTR = (uint32_t)sequence;
        NRF_PWM3->SEQ[0].CNT = 10;
        NRF_PWM3->SEQ[0].REFRESH = 0;
        NRF_PWM3->SEQ[0].ENDDELAY = 0;

        NRF_PWM3->ENABLE = 1;
    }

    //%
    void sendTest() {

        NRF_PWM3->TASKS_SEQSTART[0] = 1;
    }

    //%
    void stop() {

        NRF_PWM3->EVENTS_STOPPED = 0;
        NRF_PWM3->TASKS_STOP = 1;

        for (int i = 0; i < 100000; i++) {
            if (NRF_PWM3->EVENTS_STOPPED)
                break;
        }

        NRF_PWM3->ENABLE = 0;
        NRF_PWM3->PSEL.OUT[0] = 0xFFFFFFFF;

        pxt::getPin(100)->setDigitalValue(0);
    }
}

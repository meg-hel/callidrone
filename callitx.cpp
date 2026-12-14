#include "pxt.h"
#include "nrf.h"

namespace callitx {

    static bool initialized = false;

    // Inverted UART: 0x55, 8N1
    // 40 clock cycles per bit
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
    void init() {

        auto pin = pxt::getPin(0);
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

        NRF_PWM3->SEQ[0].PTR =
            (uint32_t)sequence;
        NRF_PWM3->SEQ[0].CNT = 10;
        NRF_PWM3->SEQ[0].REFRESH = 0;
        NRF_PWM3->SEQ[0].ENDDELAY = 0;

        NRF_PWM3->SEQ[1].PTR =
            (uint32_t)sequence;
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

        if (!initialized)
            init();

        NRF_PWM3->TASKS_SEQSTART[0] = 1;
    }

    //%
    void stop() {

        if (!initialized)
            return;

        NRF_PWM3->SHORTS = 0;
        NRF_PWM3->EVENTS_STOPPED = 0;
        NRF_PWM3->TASKS_STOP = 1;

        while (!NRF_PWM3->EVENTS_STOPPED) {
        }

        NRF_PWM3->ENABLE = 0;

        pxt::getPin(0)->setDigitalValue(0);

        initialized = false;
    }
}

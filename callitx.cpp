#include "pxt.h"
#include "nrf.h"

namespace callitx {

    //%
    void init() {

        auto pin = pxt::getPin(100);
        pin->setDigitalValue(0);

        NRF_PWM3->ENABLE = 0;

        // Connect PWM3 to physical pin P0
        NRF_PWM3->PSEL.OUT[0] = pin->name;
        NRF_PWM3->PSEL.OUT[1] = 0xFFFFFFFF;
        NRF_PWM3->PSEL.OUT[2] = 0xFFFFFFFF;
        NRF_PWM3->PSEL.OUT[3] = 0xFFFFFFFF;

        NRF_PWM3->MODE = 0;
        NRF_PWM3->PRESCALER = 0;
        NRF_PWM3->COUNTERTOP = 40;
        NRF_PWM3->DECODER = 0;

        NRF_PWM3->ENABLE = 1;
    }

    //%
    void sendTest() {

        NRF_PWM3->ENABLE = 0;
        NRF_PWM3->PSEL.OUT[0] = 0xFFFFFFFF;

        pxt::getPin(100)->setDigitalValue(1);
    }

    //%
    void stop() {

        NRF_PWM3->ENABLE = 0;
        NRF_PWM3->PSEL.OUT[0] = 0xFFFFFFFF;

        pxt::getPin(100)->setDigitalValue(0);
    }
}

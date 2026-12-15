#include "pxt.h"
#include "nrf.h"

namespace callitx {

    //%
    void init() {

        auto pin = pxt::getPin(100);
        pin->setDigitalValue(0);

        NRF_PWM3->ENABLE = 0;

        NRF_PWM3->MODE = 0;
        NRF_PWM3->PRESCALER = 0;
        NRF_PWM3->COUNTERTOP = 40;
        NRF_PWM3->DECODER = 0;

        NRF_PWM3->ENABLE = 1;
    }

    //%
    void sendTest() {

        NRF_PWM3->ENABLE = 0;

        pxt::getPin(100)->setDigitalValue(1);
    }

    //%
    void stop() {

        NRF_PWM3->ENABLE = 0;

        pxt::getPin(100)->setDigitalValue(0);
    }
}

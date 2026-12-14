#include "pxt.h"

namespace callitx {

    //%
    void init() {
        pxt::getPin(0)->setDigitalValue(0);
    }

    //%
    void sendTest() {
        pxt::getPin(0)->setDigitalValue(1);
    }

    //%
    void stop() {
        pxt::getPin(0)->setDigitalValue(0);
    }
}

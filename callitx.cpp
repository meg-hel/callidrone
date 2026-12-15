#include "pxt.h"

namespace callitx {

    //%
    void init() {
        pxt::getPin(100)->setDigitalValue(1);
    }

    //%
    void sendTest() {
        pxt::getPin(100)->setDigitalValue(0);
    }

    //%
    void stop() {
        pxt::getPin(100)->setDigitalValue(1);
    }
}

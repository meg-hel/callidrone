//% color=#485D91 icon="\uf1eb" weight=90
//% block="CalliDrone"
namespace callitx {

    //% blockId=callitx_init
    //% block="CalliDrone initialisieren"
    //% weight=100
    //% shim=callitx::init
    export function init(): void {}

    //% blockId=callitx_test
    //% block="CalliDrone Testsignal senden"
    //% weight=90
    //% shim=callitx::sendTest
    export function sendTest(): void {}

    //% blockId=callitx_stop
    //% block="CalliDrone Testsignal stoppen"
    //% weight=80
    //% shim=callitx::stop
    export function stop(): void {}
}

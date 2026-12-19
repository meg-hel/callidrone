//% color=#485D91 icon="\uf1eb" weight=90
//% block="CalliDrone"
namespace callitx {

    //% blockId=callitx_init
    //% block="CalliDrone initialize"
    //% weight=100
    //% shim=callitx::init
    export function init(): void {}

    //% blockId=callitx_test
    //% block="CalliDrone send test signal"
    //% weight=90
    //% shim=callitx::sendTest
    export function sendTest(): void {}

    //% blockId=callitx_stop
    //% block="CalliDrone stop test signal"
    //% weight=80
    //% shim=callitx::stop
    export function stop(): void {}
}

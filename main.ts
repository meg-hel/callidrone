//% color=#485D91 icon="\uf1eb" weight=90
//% block="CalliTX"
namespace callitx {

    /**
     * Initialize CalliTX on pin P0.
     */
    //% blockId=callitx_init
    //% block="CalliTX initialize"
    //% weight=100
    //% shim=callitx::init
    export function init(): void {
    }

    /**
     * Send an inverted 400 kBaud test signal.
     */
    //% blockId=callitx_test
    //% block="CalliTX send test signal"
    //% weight=90
    //% shim=callitx::sendTest
    export function sendTest(): void {
    }

    /**
     * Stop the test signal.
     */
    //% blockId=callitx_stop
    //% block="CalliTX stop test signal"
    //% weight=80
    //% shim=callitx::stop
    export function stop(): void {
    }
}

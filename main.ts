
enum CalliDroneChannel {
    //% block="Roll (CH1)"
    Roll = 0,
    //% block="Pitch (CH2)"
    Pitch = 1,
    //% block="Gas (CH3)"
    Throttle = 2,
    //% block="Yaw (CH4)"
    Yaw = 3,
    //% block="AUX1 (CH5)"
    AUX1 = 4,
    //% block="AUX2 (CH6)"
    AUX2 = 5,
    //% block="AUX3 (CH7)"
    AUX3 = 6,
    //% block="AUX4 (CH8)"
    AUX4 = 7,
    //% block="AUX5 (CH9)"
    AUX5 = 8,
    //% block="AUX6 (CH10)"
    AUX6 = 9,
    //% block="AUX7 (CH11)"
    AUX7 = 10,
    //% block="AUX8 (CH12)"
    AUX8 = 11,
    //% block="AUX9 (CH13)"
    AUX9 = 12,
    //% block="AUX10 (CH14)"
    AUX10 = 13,
    //% block="AUX11 (CH15)"
    AUX11 = 14,
    //% block="AUX12 (CH16)"
    AUX12 = 15
}

enum CalliDroneRTC2Measurement {
    //% block="Letztes Intervall"
    LastTicks = 0,
    //% block="Minimales Intervall"
    MinTicks = 1,
    //% block="Maximales Intervall"
    MaxTicks = 2,
    //% block="Anzahl Intervalle"
    IntervalCount = 3,
    //% block="Zu lange Intervalle"
    LongIntervalCount = 4,
    //% block="Zu kurze Intervalle"
    ShortIntervalCount = 5,
    //% block="Doppelte PWM-Ereignisse"
    DualEventCount = 6
}

//% color=#485D91 icon="\uf1eb" weight=90
//% block="CalliDrone"
namespace callitx {

    /** Initialisiert CalliDrone. */
    //% blockId=callitx_init
    //% block="CalliDrone initialisieren"
    //% shim=callitx::init
    //% weight=100
    export function init(): void {
    }

    /** Startet die Ausgabe des Testsignals. */
    //% blockId=callitx_test
    //% block="CalliDrone Testsignal senden"
    //% shim=callitx::sendTest
    //% weight=90
    export function sendTest(): void {
    }

    /** Stoppt die Ausgabe des Testsignals. */
    //% blockId=callitx_stop
    //% block="CalliDrone Testsignal stoppen"
    //% shim=callitx::stop
    //% weight=80
    export function stop(): void {
    }

    /** Setzt einen gespeicherten Kanalwert. Die Übertragung erfolgt separat. */
    //% blockId=callitx_set_channel
    //% block="CalliDrone setze Kanal %channel auf %value"
    //% shim=callitx::setChannel
    //% value.min=172 value.max=1811 value.defl=992
    //% weight=70
    export function setChannel(
        channel: CalliDroneChannel,
        value: number
    ): void {
    }

    /** Liest einen gespeicherten Kanalwert. */
    //% blockId=callitx_get_channel
    //% block="CalliDrone lies Kanal %channel"
    //% shim=callitx::getChannel
    //% weight=60
    export function getChannel(
        channel: CalliDroneChannel
    ): number {
        return 0
    }

    /** Übernimmt die gespeicherten Kanalwerte in die CRSF-Ausgabe. */
    //% blockId=callitx_update_channels
    //% block="CalliDrone Kanalwerte übertragen"
    //% shim=callitx::updateChannels
    //% weight=50
    export function updateChannels(): void {
    }

    /** Liest den aktuellen SoftDevice-Status. */
    //% blockId=callitx_softdevice_status
    //% block="CalliDrone SoftDevice-Status"
    //% shim=callitx::getSoftDeviceStatus
    //% weight=40
    export function getSoftDeviceStatus(): number {
        return -1
    }

    /** Liest den aktuellen RTC2-Ressourcenstatus. */
    //% blockId=callitx_rtc2_status
    //% block="CalliDrone RTC2-Status"
    //% shim=callitx::getRTC2Status
    //% weight=30
    export function getRTC2Status(): number {
        return -1
    }

    /** Liest den Reservierungs- und Aktivierungsstatus eines PPI-Kanals. */
    //% blockId=callitx_ppi_status
    //% block="CalliDrone PPI-Status Kanal %channel"
    //% shim=callitx::getPPIStatus
    //% channel.min=0 channel.max=31 channel.defl=8
    //% weight=20
    export function getPPIStatus(
        channel: number
    ): number {
        return -1
    }

    /** Liest die Kanalmaske einer PPI-Gruppe. */
    //% blockId=callitx_ppi_group_status
    //% block="CalliDrone PPI-Gruppenmaske Gruppe %group"
    //% shim=callitx::getPPIGroupStatus
    //% group.min=0 group.max=5 group.defl=0
    //% weight=10
    export function getPPIGroupStatus(
        group: number
    ): number {
        return -1
    }

    /**
     * Liest einen RTC2-Diagnosewert.
     * Zeitintervalle werden in RTC2-Ticks angegeben.
     * Ein Tick entspricht ungefähr 30,518 Mikrosekunden.
     */
    //% blockId=callitx_rtc2_measurement
    //% block="CalliDrone RTC2 lies %measurement"
    //% shim=callitx::getRTC2Measurement
    //% weight=5
    export function getRTC2Measurement(
        measurement: CalliDroneRTC2Measurement
    ): number {
        return -1
    }
}

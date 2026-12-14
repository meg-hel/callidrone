# CalliTX

CRSF / ExpressLRS transmitter extension for Calliope mini V3.

## Project

CalliTX is an experimental MakeCode extension for building
a custom ExpressLRS remote controller using the Calliope mini V3.

## Hardware

- Calliope mini V3
- RadioMaster Ranger Micro 2.4 GHz
- ExpressLRS 4.1.0
- Logic analyzer
- CRSF single-wire interface

## Version 0.0.1

Experimental inverted UART signal generator using
the nRF52833 PWM peripheral and EasyDMA.

### Signal configuration

| Parameter | Value |
|---|---|
| Output pin | P0 |
| Baud rate | 400000 |
| Data bits | 8 |
| Parity | None |
| Stop bits | 1 |
| Signal | Inverted |
| Test byte | 0x55 |

## MakeCode

Import this extension into Calliope MakeCode:

https://github.com/meg-hel/pxt-callitx

## Test functions

- Initialize CalliTX
- Start test signal
- Stop test signal

## Roadmap

- [x] Analyze Boxer CRSF communication
- [x] Reduce CRSF baud rate to 400000
- [ ] Verify PWM signal generator
- [ ] Generate valid CRSF frames
- [ ] Implement RC channels
- [ ] Implement CRC8
- [ ] Implement half-duplex communication
- [ ] Implement telemetry
- [ ] Implement arming safety and failsafe
- [ ] Develop educational MakeCode blocks

## Safety

Experimental development version.
Not ready for flight.
Do not connect the RF module during initial signal tests.

## License

MIT

## Supported targets

* for PXT/calliope

# CalliDrone

Drohnenfernsteuerung mit dem Calliope mini V3 und ExpressLRS.

## Projektidee

CalliDrone ist ein experimentelles Entwicklungsprojekt
zur Steuerung einer FPV-Drohne mit dem Calliope mini V3.

Ziel ist die Entwicklung einer eigenen programmierbaren
Drohnenfernsteuerung mit MakeCode und nativen C++-Funktionen.

Das Projekt verbindet Informatik, Elektronik, Robotik,
Funktechnik und Mikrocontroller-Programmierung.

## Hardware

### CalliDrone TX V0 – Fernsteuerung

- Calliope mini V3
- Nordic nRF52833 Mikrocontroller
- RadioMaster Ranger Micro 2,4 GHz
- ExpressLRS 4.1.0 CE-LBT
- 2S-Akku zur Versorgung des Sendemoduls

### CalliWhoop 65 – FPV-Drohne

- BETAFPV Meteor65 Rahmen
- Matrix 1S 5IN1 II Flight Controller
- 4 × 0802SE 19500KV Motoren
- Gemfan 31 mm Propeller
- BETAFPV C03 V2 FPV-Kamera
- LAVA II 280 mAh 1S-Akku
- Betaflight
- ExpressLRS 2,4 GHz

## Technisches Konzept

Die Kommunikation zwischen dem Calliope mini V3
und dem ExpressLRS-Sendemodul soll über das
CRSF-Protokoll erfolgen.

Für die Signalerzeugung wird eine native
C++-Erweiterung entwickelt.

- PWM3 des nRF52833
- Hardwaregestützte Signalerzeugung mit EasyDMA
- 400000 Baud
- Invertiertes UART-Signal
- 8 Datenbits
- Keine Parität
- 1 Stoppbit

## MakeCode-Erweiterung

Repository:

https://github.com/meg-hel/callidrone

Die Erweiterung befindet sich noch in der Entwicklung.

Aktuelle Testblöcke:

- CalliDrone initialisieren
- CalliDrone Testsignal senden
- CalliDrone Testsignal stoppen

## Entwicklungsstand

### Phase 1 – Grundlagen

- [x] FPV-Drohne aufbauen
- [x] Betaflight konfigurieren
- [x] ExpressLRS konfigurieren
- [x] Erfolgreicher Testflug
- [x] MakeCode-Erweiterung erstellen
- [x] Native C++-Funktionen testen
- [x] PWM3 initialisieren
- [x] EasyDMA testen
- [x] 400-kHz-Signal mit PulseView bestätigen

### Phase 2 – Kommunikation

- [ ] Versionsverwaltung überprüfen
- [ ] Invertiertes UART-Testsignal erzeugen
- [ ] UART-Decodierung mit 400 kBaud bestätigen
- [ ] CRSF-Datenpakete erzeugen
- [ ] CRC-Prüfsumme implementieren
- [ ] Elektrische Schnittstelle überprüfen
- [ ] Kommunikation mit ExpressLRS-Sendemodul testen

### Phase 3 – Fernsteuerung

- [ ] Joystick-Steuerung
- [ ] Kalibrierung der Steuerkanäle
- [ ] Sicherheitsfunktionen
- [ ] ARM und DISARM
- [ ] Failsafe
- [ ] Telemetrie
- [ ] Kompakte Fernsteuerung entwickeln

## Entwicklungswerkzeuge

- Microsoft MakeCode für Calliope mini
- TypeScript
- C++
- GitHub
- PulseView / sigrok
- USB-Logikanalysator mit 24 MHz
- Multimeter
- Betaflight Configurator
- ExpressLRS Configurator

## Sicherheit

Experimentelles Entwicklungsprojekt.

Die Erweiterung ist noch nicht für den Flugbetrieb
freigegeben. Erste Kommunikationstests erfolgen
ohne angeschlossene Flugmotoren beziehungsweise
mit entfernten Propellern.

## Projektstatus

Version 0.0.3 – Experimenteller Prototyp

Entwicklung seit Dezember 2026.

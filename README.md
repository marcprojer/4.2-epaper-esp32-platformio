# 4.2 Inch Epaper Module (ESP32)

## Pinbelegung ESP32 zu 4.2" ePaper (B/W/R)

- VCC -> 3.3V
- GND -> GND
- SDA -> GPIO23 (MOSI)
- SCL -> GPIO18 (SCK)
- CS -> GPIO5
- D/C -> GPIO17
- RES -> GPIO16
- BUSY -> GPIO4

## Hinweise

- Betrieb mit 3.3V.
- Hardware-Dokumentation: [WeActStudio.EpaperModule](https://github.com/WeActStudio/WeActStudio.EpaperModule/tree/master)
- Nach dem normalen Firmware-Upload zusätzlich `platformio run --target uploadfs` ausführen.

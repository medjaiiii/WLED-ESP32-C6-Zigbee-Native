# Flashing / Прошивка

**Experimental firmware. Target: ESP32-C6, 4 MB flash only.**

## Build and upload (verified clean source build on Windows)

Follow [the build instructions](../readme.md), including the dependency patch step. Then:

```sh
pio run -e esp32c6_zigbee_4MB -t upload
```

This uploads the bootloader, custom partition table, initial OTA data and application. The board may need to enter USB download mode. Back up existing firmware and configuration first. Never upload a full flash backup containing Zigbee network data to the repository.

## Binary images

A factory image, if provided as a release asset, must be generated from the build outputs, not read from a paired device. The layout used by the tested build is:

| Offset | Image |
| --- | --- |
| 0x0000 | bootloader.bin |
| 0x8000 | partitions.bin |
| 0xe000 | boot_app0.bin (matching Arduino package) |
| 0x10000 | firmware.bin |

A verified merged factory image is written at offset 0x0. An application-only image is **not** a factory image and is intended only for a device already using this exact partition layout. Do not use the application-only image to migrate from stock WLED or a different layout. No Zigbee OTA support yet.

If no binary assets have been published, build from source instead. A successful compilation does not by itself establish that a merged factory image boots on blank flash.

## Wiring

Use a suitable external supply for the LED strip. Connect grounds, use an appropriate 3.3 V-to-strip logic-level interface and keep the ESP32 supply within its specifications. Never connect 12 V directly to the ESP32. The tested DATA pin is GPIO2. The current limit is an estimate; use appropriate fusing and power wiring. External relay operation with a real load is not yet validated; leave disabled until tested.

## На русском

Используйте плату ESP32-C6 с 4 МБ Flash. Следуйте [инструкции по сборке](../README.ru.md), обязательно примените патчи. Перед прошивкой сделайте локальную резервную копию. Проект использует собственную разметку Flash.

Если готовый установочный образ опубликован и проверен, он записывается с адреса 0x0. Образ только приложения подходит лишь для устройств с уже установленной идентичной разметкой. Не используйте его для первичной установки. OTA пока нет.

Не подключайте 12 В к ESP32. Используйте общий GND и подходящий преобразователь уровней сигнала DATA (в испытанном варианте GPIO2). Реле пока не испытано под нагрузкой; оставляйте отключённым до проверки схемы. Расчётное ограничение тока не заменяет предохранитель.

# v0.6.0c-beta — First Public Release

Experimental firmware for ESP32-C6 with native Zigbee, powered by the WLED effects engine. No Wi-Fi connection is required for control or animation playback.

## Features
- Zigbee router and Zigbee2MQTT external converter
- On/off, brightness, HS and exact RGB/HEX control
- WLED effects, 72 built-in palettes and three RGB colors
- Independent power-on/off animations and durations
- Persistent settings and remote LED configuration
- Estimated current limiting and experimental external relay control

## Validation
- Tested on ESP32-C6 Super Mini (4 MB Flash) with a 12 V WS2811 COB RGB strip (20 addressable pixels).
- Clean Windows source build succeeded at revision `98febe41`.
- Earlier prototype ran for more than 21 hours without restarting.
- Automatic channel discovery and relay switching with a real load still require hardware testing.

## Installation
See [English documentation](readme.md), [Русская документация](README.ru.md) and [flashing instructions](docs/FLASHING.md).
Use only release assets generated from clean builds, not full flash dumps from paired devices. This release uses a custom partition table.

## Known limitations
No Zigbee OTA, one physical LED output, incomplete RGBW/XY support, experimental relay control and limited hardware coverage. Current limiting is an estimate, not electrical protection.

## Первый публичный бета-релиз

Нативный Zigbee на ESP32-C6 с движком эффектов WLED. Управление и настройки через Zigbee2MQTT без Wi-Fi. Поддерживаются эффекты, палитры, три RGB-цвета, независимые анимации включения и выключения, удалённая настройка ленты и сохранение параметров.

Чистая сборка успешно проверена. Автоматический поиск канала и коммутация питания через реле ещё требуют аппаратных испытаний. OTA пока отсутствует.

[План развития / Roadmap](ROADMAP.md) · [Русская документация](README.ru.md)

Thanks to the original WLED contributors and the author of [PR #5447](https://github.com/wled/WLED/pull/5447). Testing and feedback welcome!

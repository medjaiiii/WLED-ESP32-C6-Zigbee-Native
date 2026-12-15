> **v0.8.0-a3** · [Use the A/B migration guide / Инструкция для OTA](RELEASE-v0.8.0-a3.md). The single-slot instructions below are for earlier firmware only. Команды ниже предназначены только для прежней разметки.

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

## 0.7.0-beta · USB update / Обновление по USB

Use esptool 5.x. Replace COM6 with the actual port. Close any serial monitor first. Keep the backup private. Confirm the layout against `partitions_wled_zigbee_4mb.csv` in the source tree. Do not run erase-flash.

Используйте esptool 5.x. Укажите фактический порт вместо COM6 и закройте монитор порта. Сверьте разметку с `partitions_wled_zigbee_4mb.csv`. Сохраните резервную копию под уникальным именем вне каталога релиза. Не выполняйте erase-flash.

**Check the extracted files first / Сначала проверьте файлы распакованного архива (PowerShell)**

```powershell
$ErrorActionPreference = 'Stop'
Get-Content -LiteralPath .\SHA256SUMS.txt | ForEach-Object {
    if ($_ -notmatch '^([a-fA-F0-9]{64})  ([a-zA-Z0-9_.-]+)$') { throw "Invalid manifest" }
    $expected, $file = $Matches[1], $Matches[2]
    if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $expected) {
        throw "SHA256 mismatch: $file"
    }
}
```

**Backup / Резервная копия (PowerShell)**

```powershell
$backup = Join-Path $HOME ("WLED-private-{0}.bin" -f (Get-Date -Format yyyyMMdd-HHmmss))
py -m esptool --chip esp32c6 --port COM6 read-flash 0 0x400000 $backup
if ($LASTEXITCODE -ne 0 -or (Get-Item -LiteralPath $backup).Length -ne 4194304) { throw "Backup failed" }
```

**Application only / Только приложение** — existing identical layout only. Run from the extracted release directory. / Только для уже установленной идентичной разметки. Выполняйте из распакованного каталога.

```powershell
py -m esptool --chip esp32c6 --port COM6 write-flash 0x10000 WLED-Zigbee-Native-v0.7.0-beta-firmware.bin
if ($LASTEXITCODE -ne 0) { throw "Upload failed" }
```

The factory image is a separate destructive installation option for a spare board. Its blank-flash boot is still unverified. / Образ factory предназначен для отдельной полной установки на запасную плату. Он удаляет настройки и сопряжение. Запуск на пустой Flash пока не проверен.

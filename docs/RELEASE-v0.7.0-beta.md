# WLED Zigbee Native v0.7.0-beta

**Experimental build for ESP32-C6 with 4 MB flash.** This fork uses the WLED effects engine and a native Zigbee router. The firmware and the external Zigbee2MQTT converter form a matched pair. Install both when upgrading from 0.6.0c.

## Changes since 0.6.0c

- Six read-only diagnostics on endpoint 10, cluster 0xFCB0: uptime (seconds), free and minimum free heap (bytes), reset reason, Zigbee channel and flash size (bytes).
- One coordinator request for all six values every 120 seconds by default. Change the per-device option `wled_diagnostics_poll_interval` or set it to `0` to stop periodic reads. Manual MQTT GET remains available. Automatic polling requires the converter library's `modernExtend.poll` helper.
- Z2M startup, device join/announce or successful interview triggers a refresh of the 24 custom controls in four sequential reads. A drop in uptime between automatic polls triggers the same refresh if a reboot went unnoticed. A reboot before the first live sample can be missed. Standard light clusters are separate.
- Serial output no longer dumps effect and palette lists at 15 and 60 seconds. The 10-second local heartbeat remains. Add `-D WLED_ZB_DUMP_CATALOG=1` under build_flags for catalog development only.

## Installation and verification

1. Back up the device and the previous converter. Keep backups private and outside the external converters directory. Verify SHA256SUMS.txt before flashing.
2. On the existing project layout, use the **firmware** image at 0x10000 for an application-only update. The **factory** image at 0x0 overwrites all 4 MB, including settings and pairing. Do not write both images. No Zigbee OTA.
3. Replace wled-zb-c6.mjs in external_converters and restart Zigbee2MQTT. Keep only one converter for this model. Look for `WLED settings read: 24 attributes`. Allow two polling cycles for fresh uptime values. If an event was missed, a successful interview refreshes settings.
4. Check the serial version at 115200 baud and test light controls. The LED output may turn on at boot according to the stored power policy.

Development tests used an ESP32-C6 Super Mini, 20 WS2811 pixels and channel 15. The final images still require hardware testing. Blank-flash boot, relay switching under load and other channel configurations remain unverified. Review third-party redistribution terms before publishing binaries. See FLASHING.md for the partition map and precautions.

---

## Русский

**Экспериментальная сборка для ESP32-C6 с Flash 4 МБ.** При переходе с 0.6.0c обновите прошивку и конвертер Zigbee2MQTT вместе.

- Добавлены время работы, свободная память и её минимум, причина сброса, канал Zigbee и объём Flash. Координатор читает шесть значений одним запросом раз в 120 секунд. При `wled_diagnostics_poll_interval = 0` автоматический опрос отключён, ручное чтение доступно.
- При запуске Z2M, подключении устройства или успешном интервью конвертер запрашивает 24 настройки четырьмя группами. Уменьшение времени работы между автоматическими опросами тоже запускает синхронизацию. Перезагрузка до первого опроса может остаться незамеченной. Для принудительного обновления настроек можно выполнить интервью.
- Убран автоматический вывод каталогов эффектов и палитр. Локальный `WLED_ALIVE` по-прежнему выводится каждые 10 секунд.

Перед прошивкой сделайте локальную резервную копию и проверьте SHA256SUMS.txt. При совпадающей разметке используйте **firmware** с адреса 0x10000. Файл **factory** с адреса 0x0 перезаписывает все 4 МБ, включая настройки и сопряжение. Выберите один образ. Обновления по Zigbee OTA нет.

Замените wled-zb-c6.mjs в external_converters, перезапустите Z2M и проверьте сообщение `WLED settings read: 24 attributes`. Дождитесь двух обновлений времени работы. После загрузки лента может автоматически включиться согласно сохранённой настройке.

На стенде проверялась версия 0.7.0a. Новые образы требуют проверки на плате. Загрузка на пустой Flash, реле под нагрузкой и работа на других каналах пока не подтверждены. До публикации бинарников необходимо проверить условия распространения сторонних компонентов. Подробности в FLASHING.md.

## Maintainer build / Сборка пакета

After building the standard esp32c6_zigbee_4MB environment from a clean checkout, run the following command using Python with esptool 5.x. Set PLATFORMIO_CORE_DIR to the same isolated directory used for the build. The output directory must be new.

После чистой сборки выполните команду в окружении Python с esptool 5.x. Используйте тот же PLATFORMIO_CORE_DIR, что и при сборке. Укажите новый каталог.

```sh
python scripts/package_beta.py --out build_output/v0.7.0-beta
```

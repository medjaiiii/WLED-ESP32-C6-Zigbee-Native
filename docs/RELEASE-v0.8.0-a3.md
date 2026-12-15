# WLED Zigbee Native v0.8.0-a3 · ESP32-C6 4 MB

**Experimental prerelease for LED strips.** This is a staged migration for existing test devices. Keep USB recovery accessible. The installer checks the exact 0.7.0-beta application, bootloader and partition table before writing. It will refuse 0.6.x, stock WLED, blank devices and other builds.

- Zigbee OTA through Zigbee2MQTT with application-level ECDSA P-256 authentication and SHA-256 image verification. Each installation uses its owner's signing key.
- Two 1,966,080-byte slots. The 1,857,600-byte a3 application leaves 108,480 bytes free. The first USB migration reformats the WLED filesystem to 104 KiB. It leaves NVS and the Zigbee partitions outside the write ranges.
- 160 strip effects and 72 palettes. Existing strip effect IDs are preserved. Matrix modes are omitted. Use the bundled external converter.
- On the test board, USB migration, network rejoin, discovery of a3 and transfer to the inactive slot were observed. Light control remained responsive during transfer. Successful activation and rollback on physical hardware still need verification. Allow several hours for a full transfer.

## Installation

1. Download and unpack the migration kit. Verify SHA256SUMS.txt. Use Python 3.10+ with cryptography and esptool 5.x. Back up your settings. Close the serial monitor.
2. Run `py ota.py prepare` in the extracted kit. Keep `~/.wled-zb-c6/signing-key.pem` private, encrypted in backups and out of the repository. The local key file is unencrypted. If you already provisioned a1 or a2, first check that your original key exists and **skip the USB step**.
3. For an exact 0.7.0-beta installation only, run `py ota.py install --port COM6` with the correct port. The tool saves a full private backup, validates it and asks for INSTALL before changing the layout. Power loss during migration may require USB recovery. Expect a1, OTA client enabled and Zigbee join. Do not use a raw application or PlatformIO upload to migrate.
4. Save the previous converter outside external_converters. Replace it with wled-zb-c6.mjs. Copy both generated files from z2m/ alongside configuration.yaml. For the OTA screen add the following property to the existing OTA section, preserving any other entries. Merge an existing custom index instead of replacing it.

```yaml
ota:
  zigbee_ota_override_index_location: wled-index.json
```

5. Restart Zigbee2MQTT and interview the existing device. Check endpoint 10 for genOta output. Verify the offered version 524291 (0x00080003). Start the update once and keep power and the coordinator on. The firmware should confirm after 20 continuous seconds on Zigbee. The 180-second guard runs only after the usermod starts. An early hang may require manual recovery.
6. Verify 0.8.0-a3, brightness, LEDs, settings and a cold boot. Avoid flashing older single-slot applications over this layout. A full backup restoration replaces all device data including network counters.

[Zigbee2MQTT OTA guide](https://www.zigbee2mqtt.io/guide/usage/ota_updates.html)

## Русский

**Экспериментальная версия для ESP32-C6 с 4 МБ и адресной ленты.** Доступны 160 эффектов с прежними номерами и 72 палитры. Для матриц используйте другую сборку. Обновления подписываются локально. Универсального подписанного файла OTA нет.

На реальной плате проверены миграция по USB, возврат в сеть, обнаружение a3 и начало передачи в резервный слот. Во время передачи управление светом работало. Успешная загрузка a3 после передачи и аппаратный откат требуют проверки. Передача может занять несколько часов.

1. Сохраните настройки и проверьте контрольные суммы. Комплект миграции подходит только для точного образа 0.7.0-beta. На пустой плате и с 0.6.x установщик остановится. Оставьте доступ к USB. Файловая система WLED при миграции очищается и уменьшается до 104 КиБ.
2. В распакованном комплекте выполните `py ota.py prepare` с Python 3.10+, cryptography и esptool 5.x. Сохраните закрытый ключ и дамп в защищённом месте. Для уже установленной a1 или a2 сначала проверьте наличие оригинального ключа, затем пропустите шаг 3.
3. Закройте монитор порта и выполните `py ota.py install --port COM6`, указав свой порт. После резервного копирования и проверок подтвердите запись словом INSTALL. Загрузчик, разделы NVS и Zigbee не перезаписываются. Дождитесь a1 и подключения к сети.
4. Замените внешний конвертер, перенесите оба файла из z2m/ к configuration.yaml и настройте локальный индекс по примеру выше. Перезапустите Zigbee2MQTT и повторите интервью устройства. Запускайте обновление только после проверки версии 524291. Сохраняйте питание во время передачи.
5. Проверьте запуск a3, подтверждение после подключения к сети, сохранность настроек, управление и повторное включение питания. Старое приложение для одного слота слишком велико для новой разметки. Подробные инструкции по восстановлению есть в START-RU.md комплекта.

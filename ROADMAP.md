# Roadmap / План развития

[English README](readme.md) · [Русский README](README.ru.md)

The milestones below are tentative, not release dates or guarantees. / Этапы предварительные, без обещания конкретных сроков.

## 0.6.0c — first experimental beta / первая экспериментальная бета

- [x] Native Zigbee router and Zigbee2MQTT integration / Нативный Zigbee-роутер и интеграция Zigbee2MQTT
- [x] On/off, brightness, HS and three RGB colors / Питание, яркость, HS и три RGB-цвета
- [x] WLED effects, 72 palettes, speed and intensity / Эффекты, палитры, скорость и интенсивность
- [x] Independent power-on/off transitions / Независимые анимации включения и выключения
- [x] Persistent settings and power restoration policy / Сохранение настроек и восстановление питания
- [x] Remote LED hardware configuration / Удалённая настройка ленты
- [x] Direction and estimated current limit / Направление и расчётное ограничение тока
- [x] External relay configuration implemented; load testing pending / Настройки реле реализованы; испытания под нагрузкой впереди
- [x] Configurable Zigbee channel mask; automatic scanning build verified, hardware testing pending / Настраиваемая маска каналов; автоматический поиск собран, аппаратная проверка впереди
- [x] Clean source build on Windows / Чистая сборка на Windows
- [ ] Verified factory image and downloadable release assets / Проверенный установочный образ и файлы релиза

## 0.7.x — reliability / надёжность

- [ ] Relay electrical and sequencing tests, including reboot and rapid switching / Испытания реле, включая перезапуск и быстрое переключение
- [ ] Fresh pairing on multiple Zigbee channels / Первичное подключение на разных каналах
- [ ] Full factory reset distinct from network reset / Полный заводской сброс отдельно от сброса сети
- [x] Uptime, heap and device diagnostics / Uptime, свободная память и диагностика
- [x] Grouped settings refresh on startup, join events and detected reboot / Групповое чтение настроек при запуске, подключении и обнаружении перезагрузки
- [ ] Further configuration validation and persistence checks / Дополнительная проверка валидации и сохранения настроек
- [ ] Reproducible CI build and dependency/license review / Воспроизводимая CI-сборка и проверка зависимостей и лицензий

## 0.8.x — everyday usability / удобство

- [ ] Local presets: save and recall over Zigbee / Локальные пресеты: сохранение и вызов через Zigbee
- [ ] Preset/scene integration with Zigbee2MQTT and Home Assistant / Интеграция пресетов и сцен
- [ ] Improve XY color behavior and RGBW support / Улучшение XY и RGBW
- [ ] Better installation instructions and board compatibility / Инструкции и совместимость плат

## 0.9.x and beyond / дальнейшее развитие

- [ ] Segment configuration and control / Настройка и управление сегментами
- [ ] Multiple outputs, subject to hardware resources / Несколько выходов при наличии ресурсов
- [ ] Configuration import/export / Импорт и экспорт конфигурации
- [ ] Investigate Zigbee OTA on 4 MB flash; assess partition layout, firmware size and recovery first / Исследование Zigbee OTA на 4 МБ: размер прошивки, разметка Flash и восстановление
- [ ] Wider coordinator, router and LED strip testing / Испытания с другими координаторами, роутерами и лентами

## Help wanted / Чем можно помочь

Reports from different ESP32-C6 boards, LED types, Zigbee channels and long-running installations are particularly useful. Please include firmware and Zigbee2MQTT versions, hardware details, steps to reproduce and sanitized logs. Do not share network keys or full flash dumps.

Особенно полезны результаты испытаний на других платах ESP32-C6, типах лент, каналах Zigbee и длительной эксплуатации. Указывайте версии, оборудование, шаги воспроизведения и обезличенные логи. Не публикуйте ключи сети и полные дампы Flash.

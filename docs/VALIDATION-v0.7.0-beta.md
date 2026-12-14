# v0.7.0-beta · Release candidate

Source base: `cda5c7af` with the beta version and serial catalog changes in this commit. [Earlier bench results](VALIDATION-v0.7.0a.md) refer to development firmware. No device was flashed as part of this build.

## Local verification · 2026-12-15

- [x] Linux x86_64 build for `esp32c6_zigbee_4MB` using the unmodified example override. PlatformIO 6.2.0, PIOArduino 55.03.37, Arduino ESP32 3.3.7, GCC 14.2.0 (20251107), NeoPixelBus 2.9.0 (78d3b02), both project patches. Tool packages were staged locally in an isolated core. This does not test a fresh unattended installation.
- [x] PlatformIO size report: static RAM 105664/327680 B, application flash usage 2123230/3145728 B. Dependency warnings included shadowed variables, a discarded const qualifier in esp_dmx and a deprecated header. No build errors.
- [x] Confirmed Zigbee usermod is linked, version and heartbeat are present. Catalog strings are absent. Preprocessor checks cover the omitted, 0 and 1 catalog flag settings.
- [x] Reran all 11 converter tests with both zigbee-herdsman-converters 25.122.0 and 26.139.0 using simulated endpoints.
- [x] esptool 5.7.0 verified both image headers, checksums and validation hashes. The partition table matches the CSV. Checked all offsets, application bytes and erased padding in the factory image. Verified the package manifest.

| Build artifact | Bytes | SHA-256 for this build only |
| --- | ---: | --- |
| firmware | 2241312 | `1d9324ba085a5aec7275f1e4b6635142988d1629852a8115f38c5bbf95a7afa8` |
| factory | 4194304 | `81531f1bbf75ce38715fd2ef478743e69635d69d7eb3a9fa376fb1087bfdaaeb` |

## Pending bench checks

- [ ] Back up the existing controller. On the matching layout, update only the application. Confirm the serial version at 115200 baud, retained Zigbee pairing, settings, and no catalog output through 70 seconds.
- [ ] Confirm standard on/off, brightness, color, effect changes and unloaded relay sequencing. Return to the recorded settings.
- [ ] After a live uptime sample above 120 s, reset the controller. Check one settings refresh and at least two subsequent diagnostic polls without another refresh.
- [ ] On a spare 4 MB ESP32-C6, check a blank-flash factory boot and fresh pairing. Real-load switching and other hardware configurations remain unverified.

## Before publishing

Review third-party binary distribution and licenses. The inherited upstream tag workflow targets default WLED environments. Do not rely on it for Zigbee release assets. Use only a verified package built for the correct environment. Keep flash backups and network credentials private.

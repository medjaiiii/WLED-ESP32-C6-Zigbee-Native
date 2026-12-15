# v0.7.0-beta · Release candidate

Source base: `cda5c7af` with the beta version and serial catalog changes in `42666ff0`. [Earlier bench results](VALIDATION-v0.7.0a.md) refer to development firmware. No device was flashed as part of this build.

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

## Bench checks

- [x] Observe successful native Zigbee join and connected heartbeats through uptime 70 s, with no automatic catalog output at 15 or 60 s.
- [x] Verify that the controller applies and saves effect changes and processes standard OFF and ON commands.
- [ ] Confirm the exact startup banner or Basic SWBuildID and that the upgrade retained pairing without re-pairing.
- [x] Observe the GPIO6 relay power-on path before the ON transition after an extended OFF interval.
- [ ] Check brightness, color and visible effect playback. Return to the recorded settings.
- [ ] Measure unloaded GPIO6 levels and timing to verify electrical switching separately.
- [ ] After a live uptime sample above 120 s, reset the controller. Check one settings refresh and at least two subsequent diagnostic polls without another refresh.
- [ ] On a spare 4 MB ESP32-C6, check a blank-flash factory boot and fresh pairing. Real-load switching and other hardware configurations remain unverified.

### First serial run after the beta build

- The supplied 115200 baud excerpt begins after the version banner. The custom cluster and version attribute registered, JOIN SUCCESS was logged, and attribute checks 0–3 passed. Registration alone does not establish the version string.
- Free heap was 249164 B from uptime 10–60 s and 248892 B at 70 s. This short trace does not establish a memory trend.
- Effect IDs 46 (Gradient) and 48 (Rolling Balls) were applied with palette 11, speed 101 and intensity 128. Each was followed by a save message. OFF mode 4 and ON mode 5 both used 500 ms. The reported level was 254 and RGB remained 0,0,255.
- No relay power-on line was captured. A quick OFF/ON before delayed switch-off can leave the relay active. The firmware does not print a dedicated relay-off line.

### Extended OFF interval and relay startup

- The OFF command fell between the 610 and 620 s heartbeats. Between 650 and 660 s, the controller logged `WLED_RELAY: Power ON GPIO6, wait 350 ms` before the mode 5 ON transition (500 ms). This confirms that the controller had reached its internal off state and entered the configured relay startup path. The log does not measure GPIO voltage, actual delay or load switching.
- A second OFF command followed. All three commands were followed by save messages. Every heartbeat from 560 through 680 s showed connected=1 and 248892 B free heap. The last reported light state was OFF, with level 254 and RGB 0,0,255.

## Before publishing

Review third-party binary distribution and licenses. The inherited upstream tag workflow targets default WLED environments. Do not rely on it for Zigbee release assets. Use only a verified package built for the correct environment. Keep flash backups and network credentials private.

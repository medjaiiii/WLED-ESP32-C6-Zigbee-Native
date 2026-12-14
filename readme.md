# WLED Zigbee Native

**English** | [Русский](README.ru.md)

[Roadmap](ROADMAP.md) · [Flashing guide](docs/FLASHING.md) · [0.7.0-beta changes](docs/RELEASE-v0.7.0-beta.md)

**Addressable LED lighting. Native Zigbee. No Wi-Fi required.**

An independent experimental fork of WLED, bringing its
powerful LED effects engine to ESP32-C6 devices with
native Zigbee connectivity.

<img src="zigbee2mqtt/WLED-ZB-C6.png" alt="WLED-ZB-C6" width="240">

## Features

- Native Zigbee control without Wi-Fi
- Zigbee2MQTT integration
- Six read-only diagnostics with adjustable polling
- Automatic refresh of 24 settings on Zigbee2MQTT startup and detected reboots
- Full WLED effects catalog
- 72 built-in color palettes
- Adjustable effect speed and intensity
- Three independent RGB colors
- Exact RGB/HEX color control
- Independent power-on and power-off animations
- Configurable transition duration
- Persistent local settings
- Remote LED hardware configuration
- Configurable power restoration behavior
- LED strip direction control
- Estimated current limiting
- Optional external power relay (experimental)

## Zigbee2MQTT screenshots

<img src="docs/screenshots/device-info.png" alt="Zigbee2MQTT device information" width="650">

| Colors and effects | Transitions and hardware |
| --- | --- |
| <img src="docs/screenshots/effects-config.png" alt="Colors and effects" width="320"> | <img src="docs/screenshots/hardware-config.png" alt="Transition and strip settings" width="320"> |

[View all screenshots and settings](docs/screenshots/README.md).

## Supported hardware

The current prototype has been tested on:

- ESP32-C6 Super Mini
- ESP32-C6FH4, 4 MB flash
- WS2811 addressable COB RGB LED strip
- 12 V external LED power supply
- 20 addressable pixels
- Zigbee2MQTT

The controller is powered separately from the LED strip.
A common ground is required for the DATA signal, and a suitable
logic-level shifter is recommended. The tested DATA pin is GPIO2.

Never connect 12 V directly to the ESP32.

The external power relay must be suitable for the load
voltage and current. Use a DC-rated switching device
for DC LED strips. Keep relay control disabled until the switching
circuit has been tested with the actual load.

## Getting started

### Build from source

Requirements:

- Git
- Python 3.12
- PlatformIO / PIOArduino
- Node.js and npm (for WLED build scripts)
- ESP32-C6 board with 4 MB flash

This build uses PIOArduino 55.03.37 and Arduino ESP32 3.3.7.
Dependency patches modify installed libraries; use an isolated PlatformIO
environment to avoid affecting other projects.

Copy the configuration example:

    cp platformio_override.zigbee.ini.example platformio_override.ini

On Windows PowerShell:

    Copy-Item platformio_override.zigbee.ini.example platformio_override.ini

Install dependencies:

    pio pkg install -e esp32c6_zigbee_4MB

Apply the required dependency patches:

    python scripts/apply_patches.py

Build:

    pio run -e esp32c6_zigbee_4MB

Upload:

    pio run -e esp32c6_zigbee_4MB -t upload

Back up existing firmware and configuration before flashing.
This project uses a custom flash partition table.

### Zigbee2MQTT

Install the external converter from:

    zigbee2mqtt/wled-zb-c6.mjs

Enable joining in Zigbee2MQTT and power on the controller.

Hold BOOT for five seconds and release to reset Zigbee
pairing if necessary.

The device is identified as:

- Manufacturer: Medjai
- Model: WLED-ZB-C6

### Diagnostics and settings refresh

Use the converter from the same release as the firmware. The device option
`wled_diagnostics_poll_interval` defaults to 120 seconds. One coordinator
request reads uptime, free and minimum free heap, reset reason, Zigbee
channel and flash size. Set it to `0` to keep only manual diagnostics
and event-driven settings refresh.

Z2M startup, join, announce or a successful interview triggers four grouped
reads of the 24 settings. A drop in uptime between two automatic polls also
triggers a refresh. A reboot before the first poll may go undetected.
See [release notes](docs/RELEASE-v0.7.0-beta.md) for limitations.

### Zigbee channel

The default build is configured to scan all Zigbee channels (11–26).
Automatic channel discovery has not yet been verified on physical hardware;
the prototype was tested on channel 15.

To restrict commissioning to a specific channel,
add this build flag, for example:

    -D WLED_ZIGBEE_CHANNEL=15

## Current status

This branch prepares the experimental 0.7.0-beta build.

The prototype has been tested on real hardware.
An earlier development build ran for more than 21 hours
without a restart. A clean Windows build with freshly installed
and patched dependencies has also completed successfully.

This is not a production-ready firmware release.

[Previous release v0.6.0c-beta](https://github.com/medjaiiii/WLED-ESP32-C6-Zigbee-Native/releases/tag/v0.6.0c-beta). A clean build is confirmed, but the merged factory image has not yet been boot-tested on blank hardware. Third-party binary redistribution review is pending. Until these checks are complete, prefer building from source; the factory image overwrites all 4 MB of flash, including settings and Zigbee pairing data.

## Known limitations

- Zigbee OTA is not implemented
- One physical LED output is currently supported
- Multi-segment configuration and presets are planned
- Some WLED effects require audio input or a 2D matrix
- Standard HS color control is supported
- XY color conversion has known inaccuracies
- RGBW white-channel control is not fully implemented
- Current limiting is an estimate, not electrical protection
- External relay operation needs further hardware testing
- Broad hardware and Zigbee network compatibility testing
  is still required

## Feedback and contributions

Testing, bug reports and contributions are welcome.

Please include board model, firmware version, LED type,
Zigbee2MQTT version and relevant logs when reporting issues.

Never share full flash dumps or Zigbee network keys.

## Credits and license

Based on WLED by Christian Schwinne and the WLED contributors.

Upstream project:
https://github.com/wled/WLED

Base revision: 869039f6

Initial Zigbee implementation:
https://github.com/wled/WLED/pull/5447

This fork extends the original work with native Zigbee
commissioning, persistent configuration, custom Zigbee
attributes and Zigbee2MQTT integration.

Fork development: Medjai, December 2026.

Development was assisted by ChatGPT.
The firmware has been compiled and tested on physical hardware.

This is an independent project and is not an official
WLED release.

Licensed under the EUPL v1.2 or later.
See LICENSE for the original license and copyright notices.

Third-party dependencies retain their respective licenses.

[Original WLED documentation](README.upstream.md).

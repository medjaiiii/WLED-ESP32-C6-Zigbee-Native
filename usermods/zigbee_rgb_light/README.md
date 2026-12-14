# WLED Zigbee Native usermod

This fork targets an ESP32-C6 with 4 MB flash. The tested configuration runs as a native Zigbee router with Wi-Fi disabled. Firmware features and build instructions are in the [English](../../readme.md) and [Russian](../../README.ru.md) guides.

Use the supplied [PlatformIO configuration](../../platformio_override.zigbee.ini.example), custom partition table and [dependency patches](../../scripts/apply_patches.py). Building with only the usermod name in a generic WLED profile is insufficient. Pair it with the matching [Zigbee2MQTT converter](../../zigbee2mqtt/wled-zb-c6.mjs).

## Endpoint 10

| Cluster | Purpose |
| --- | --- |
| 0x0000 | Device identification and firmware SWBuildID |
| 0x0006 | On/off |
| 0x0008 | Brightness |
| 0x0300 | Color control |
| 0xFCB0 | Custom WLED controls (IDs 0–23) and read-only diagnostics (IDs 24–29) |

The firmware refreshes local diagnostic values every 10 seconds while connected. The converter reads them over Zigbee in a single request every 120 seconds by default. Local serial heartbeats at 115200 baud are independent of network polling.

## Development

To regenerate the catalog lists in Serial, set `-D WLED_ZB_DUMP_CATALOG=1` under the environment's build_flags and rebuild. The two dumps run after 15 and 60 seconds. Omit the flag for release builds.

See [bench notes](../../docs/VALIDATION-v0.7.0a.md) for diagnostic IDs, control synchronization and test coverage.

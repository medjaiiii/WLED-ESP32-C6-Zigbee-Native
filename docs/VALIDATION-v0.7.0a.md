# v0.7.0a — development validation

Not a public release. The v0.6.0c beta branch and tag remain unchanged.

## Relay GPIO validation (2026-12-12)

- GPIO6, unloaded output; no power switching module attached.
- Serial evidence: changing polarity while light was on was rejected; enable and configuration save succeeded; power-on sequencing logged the configured 1000 ms delay before the animation.
- Tester reported successful remaining checks: delayed power-off, active-low polarity and restoration after reboot.
- Physical load switching, electrical protection, startup glitches and precise timing measurements are not yet validated. Keep relay control disabled when no suitable switching circuit is connected.

## First diagnostics increment

Read-only attributes on endpoint 10, cluster 0xFCB0. Existing control IDs 0–23 are unchanged.

| Attribute ID | Zigbee type | MQTT property | Unit |
| --- | --- | --- | --- |
| 24 | uint32 | wled_uptime | s |
| 25 | uint32 | wled_free_heap | B |
| 26 | uint32 | wled_min_free_heap | B |
| 27 | uint32 | wled_reset_reason | translated ESP-IDF reason |
| 28 | uint32 | wled_zigbee_channel | channel (0 = unknown) |
| 29 | uint32 | wled_flash_size | B |

Samples update locally every 10 seconds when connected. No unsolicited Zigbee reports or flash writes are introduced. Read values using the diagnostic property GET controls or MQTT /get. Use the converter from the same development branch; the v0.6 firmware does not implement these attributes.

## Test checklist (pending)

- [ ] Compile using the existing patched PIOArduino 55.03.37 / Arduino ESP32 3.3.7 toolchain.
- [ ] USB upload without erase on a device with the existing partition layout.
- [ ] Verify Zigbee reconnect, retained settings and six diagnostic GET values.
- [ ] Confirm uptime increases, minimum heap is no greater than current heap, channel matches coordinator, flash size is 4194304 B.
- [ ] Verify reset reason after reboot and preservation of the old control attributes.
- [ ] Check that new diagnostic properties have no SET controls.
- [ ] Check effect playback and existing relay behavior for regressions.

Boot counter, FPS, current estimate and periodic network reporting are deferred. They need additional design and validation.

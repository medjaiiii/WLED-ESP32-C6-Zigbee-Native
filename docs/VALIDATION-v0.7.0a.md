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

Samples update locally every 10 seconds when connected. No unsolicited Zigbee reports or flash writes are introduced. Read values using MQTT /get; the tested frontend did not display manual GET buttons for the diagnostic properties. Use the converter from the same development branch; the v0.6 firmware does not implement these attributes.

## Test checklist (partially completed)

- [x] Compile using the existing patched PIOArduino 55.03.37 / Arduino ESP32 3.3.7 toolchain.
- [x] USB upload without erase on a device with the existing partition layout.
- [x] Verify Zigbee reconnect, retained settings on the controller and six diagnostic GET values.
- [x] Confirm uptime increases, minimum heap is no greater than current heap, and flash size is 4194304 B.
- [ ] Compare the reported Zigbee channel (15) with the coordinator configuration.
- [x] Record the reported reset reason after reboot and verify that the 24 control attributes still read back with the expected values.
- [x] Check that new diagnostic properties have no SET controls (Zigbee2MQTT UI screenshot).
- [ ] Check effect playback and existing relay behavior for regressions.

Boot counter, FPS, current estimate and device-initiated periodic reporting are deferred. They need additional design and validation.

## Bench evidence (2026-12-13)

- Firmware source revision `1790c888` compiled successfully: 505.50 s, RAM 105672/327680 B, reported Flash usage 2124456/3145728 B.
- USB update retained Zigbee pairing and controller configuration. Boot log confirmed v0.7.0a, cluster registration and JOIN SUCCESS. Free heap was stable at 249168 B in the observed heartbeat window.
- Initial tests produced read timeouts on both custom and standard clusters, and a custom write timeout despite the controller applying and saving the command. Following controller reboot and converter update, all six diagnostic reads succeeded. Converter revision `966c0436` accepts the string cluster identifier "64688" in addition to numeric and named forms. The separate cause of the earlier ZCL timeouts remains unconfirmed.
- At 01:13:27 local test time, six diagnostic values were published to MQTT and displayed in Zigbee2MQTT: uptime 685 s, free heap 249168 B, minimum free heap 232672 B, reset reason USB, Zigbee channel 15, flash size 4194304 B.
- Remaining: repeat uptime read, verify readback of old custom attributes and reconcile cached state (speed and relay settings differed between prior serial and MQTT observations), confirm standard read/write reliability, and implement/test periodic telemetry. No automatic telemetry is claimed at this checkpoint.

## Lightweight coordinator polling experiment (2026-12-13)

Converter revision `a3f031c1` adds optional automatic polling using the zigbee-herdsman-converters modernExtend.poll helper, when available. The tested firmware v0.7.0a is unchanged. Every 120 seconds by default, the coordinator reads all six diagnostic attributes (24–29) in one ZCL request to endpoint 10. The next poll is scheduled by the helper after completion; no additional firmware timers, flash writes, or unsolicited reports are introduced. Set the device-specific option `wled_diagnostics_poll_interval` to 0 to disable or increase the interval (up to 3600 s in the UI). Older installations without the helper retain manual GET. See the bench results below for the tested Z2M installation.

- [ ] Verify normal light controls after the confirmed Z2M restart.
- [x] Observe at least two automatic updates with increasing uptime, without sending manual GET.
- [x] Check the supplied ten-minute polling log for ZCL timeouts, resets and heap changes.
- [ ] Compare physical temperature with polling enabled and disabled under identical LED effect, brightness and supply conditions.
- [x] Verify disabling polling stops automatic uptime updates while manual GET still works.
- [x] Observe resumed 120 s polling after restoring the interval. An immediate live option change without a Z2M restart was not isolated.

## Polling results (2026-12-14)

- Six consecutive MQTT state publications from 23:08:12 to 23:18:12 local time carried uptime values of 79456, 79576, 79696, 79816, 79936 and 80056 s. All five intervals and uptime increments were 120 s. Saving the existing 120 s setting at 23:12:07 did not interrupt the sequence.
- Free heap was 249168 B and minimum free heap was 232672 B in all six publications. No timeout or reset appeared in this window. The board temperature was estimated at about 40 °C during polling. No controlled comparison was made.
- The tester observed that uptime stopped updating automatically at interval 0 and refreshed on manual request. The interval was then restored to 120 s. The local serial heartbeat continues every 10 s independently.
- A mock endpoint test of the converter verified a single read of IDs 24–29 per poll callback and individual GET mappings for IDs 2, 19, 21, 22 and 23. This test did not exercise the radio or scheduler.

## Control readback (2026-12-14)

- [x] Verify that manual GET refreshes the five previously inconsistent custom values.

The MQTT state published before the test and the final state at 23:29:34 differed as follows. The final values match earlier serial observations. No same-boot serial capture accompanied this GET.

| Property | Earlier MQTT value | After GET |
| --- | --- | --- |
| `wled_speed` | 100 | 101 |
| `wled_relay_enabled` | Disabled | Enabled |
| `wled_relay_polarity` | Active LOW | Active HIGH |
| `wled_relay_on_delay` | 1000 ms | 350 ms |
| `wled_relay_off_delay` | 1900 ms | 1000 ms |

The first supplied publication already showed speed 101 and the relay enabled. Subsequent publications updated polarity and then each delay. The converter reads each requested control separately. These snapshots are consistent with stale cached values being replaced as replies arrive. The earlier reason for the stale values is unresolved. Diagnostic polling reads only IDs 24–29.

### Next bench checks

- The automatic uptime cadence was confirmed in the subsequent reset test below.
- Confirm a standard On/Off read separately via a fresh endpoint 10 `genOnOff` read response or a controlled test. The unchanged `state` value of ON in these snapshots alone cannot verify it.

Do not add FPS, chip temperature, current estimate, or a persistent boot counter until the basic telemetry is stable and a real need is identified.

## One-shot control sync (2026-12-14, development converter)

Replace only the external converter. No firmware update, erase or re-pairing is required. Back up the previous file outside the external converters directory.

- On Z2M start, device join, device announce or successful interview, wait 2 s for the event burst to settle. Read endpoint 10, cluster 0xFCB0 in four sequential batches: IDs 0–5, 6–11, 12–17 and 18–23. Existing read-response converters update the state as replies arrive. These are reads only, including the Apply attribute. Standard light clusters are outside this refresh.
- Jobs are per device. A stop cancels pending work. A failed or incomplete read ends the pass. A fresh join event during a failed pass allows one new pass. There is no periodic control refresh or timer-based retry loop. Without an event, a decrease in polled uptime can also trigger a one-shot read (see below).
- The diagnostic interval still controls only IDs 24–29. Setting it to 0 leaves one-shot control sync and manual GET available.
- Local tests: Node 24, zigbee-herdsman-converters 25.122.0 and 26.139.0, simulated endpoint. Run `node --test test/zigbee2mqtt/wled-sync.test.mjs` with the library installed locally. Seven tests passed with each version. A separate simulated ZCL read-response round trip recovered all 24 fields. See below for the first hardware test.

### Hardware validation

- [x] Confirm a successful device interview triggers a single complete 24-attribute read on the ESP32-C6.
- [x] Restart Z2M without sending manual GET. Check the log for `WLED settings read: 24 attributes` once for the device. Confirm speed, relay, RGB, hardware and current-limit values in MQTT. On failure look for `WLED settings sync stopped`.
- [ ] Observe a controller rejoin/announce and confirm one new sync. Check for unsolicited relay switching, effect changes or duplicate reads.
- [ ] Verify ordinary diagnostic polling and manual GET still work. With interval 0, control sync should run once on startup and no periodic diagnostic updates should follow.

#### Interview-triggered sync (2026-12-14)

- The manually requested interview succeeded at 23:45:27. Four MQTT state publications followed at 23:45:29, 23:45:32 and twice at 23:45:35. The converter logged `WLED settings read: 24 attributes` once at 23:45:35. All four batches passed the response-length check. No timeout or sync error appeared in this excerpt.
- The MQTT snapshot before the interview already contained 24 controls and six diagnostics. Control values stayed unchanged throughout, including RGB order, WS2811 / WS2812 RGB (800 kHz), 850 mA, speed 101, and GPIO6 relay enabled, active high, 350/1000 ms. This run verifies read completion but does not demonstrate correction of a stale field.
- A manual uptime GET at 23:44:53 returned 81666 s. Uptime advanced to 81706 s at 23:45:42. This short window does not establish a 120 s cadence. No Z2M startup or controller rejoin event was captured.

#### Controller reset without an observed announce (2026-12-14)

- On converter `3696db69`, the last complete sync in the supplied log belonged to the earlier interview. Automatic uptime increased from 81706 to 81826 s, fell to 55 s at 23:49:45, then increased to 175, 295, 415, 535 and 655 s. The reported reset reason changed from USB to Power on. No subsequent announce, join or control sync was visible through 23:59:48. Unchanged MQTT control fields could still be cached.
- Diagnostic polling continued across the reboot. MQTT publication intervals were 120–123 s. The underlying reason for the missing event is unknown.

#### Uptime fallback (2026-12-15)

Each device compares live uptime samples from the existing diagnostic poll. A decrease schedules one ordinary control sync. A successful event sync retires the preceding baseline to avoid reading the same settings again. Manual GET and cached MQTT state never trigger this fallback. No additional periodic traffic, firmware changes or persistent state are required.

The first live sample establishes a baseline. No decrease can be detected with polling disabled, before that sample, or if the new uptime has already reached the previous value. Startup and join-related sync remain independent of polling.

- [x] Replay the observed uptime sequence with a simulated endpoint. Expect exactly one extra set of four control reads. All 11 tests passed on zigbee-herdsman-converters 25.122.0 and 26.139.0.
- [x] Reset the controller with Z2M running and a live baseline. Confirm one complete 24-attribute read triggered by `WLED uptime decreased`.
- [ ] Check the next two ordinary diagnostic polls for increasing uptime without another control sync.

#### Startup and reset before first poll (2026-12-15)

- The saved converter matched `dad2c871` apart from trailing whitespace. Z2M restarted at 00:04:19. Four state messages followed at 00:04:23–24 and a single 24-attribute success log appeared at 00:04:24. All 24 control fields were present, including speed 101, GPIO6 active high, 350/1000 ms, RGB order, 20 pixels on GPIO2 and 850 mA.
- The startup snapshots carried cached uptime 895 s. Control reads request IDs 0–23 only. The first automatic diagnostic reply after startup already showed 55 s at 00:06:21, followed by 175 s at 00:08:21 and 295 s at 00:10:22. There was no observed announce or second control sync.
- The reset occurred before a live baseline was available. This verifies startup sync and ordinary polling.

#### Reset between live polls (2026-12-15)

- At 00:18:25 the converter logged an uptime decrease from 655 to 65 s. The diagnostic sample reported Power on, channel 15, free heap 249168 B and minimum free heap 232672 B.
- At 00:18:27 four MQTT state publications were followed by one successful 24-attribute read log. The two seconds are measured from detection, not from physical reset. No manual GET, interview, announce or timeout appeared in this excerpt.
- The control values matched the earlier settings, including Fire Flicker (45), Rainbow (11), speed 101, intensity 128, 20 pixels on GPIO2, RGB order, 850 mA, and relay enabled on GPIO6 active high with 350/1000 ms delays. This confirms readback, not physical relay operation.
- The excerpt ends at sync completion. Later polling and the absence of duplicate syncs still need observation on hardware.

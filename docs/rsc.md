# Zwift Running / virtual footpod (RSC)

Select Running Speed and Cadence (RSC) to present the rower as a BLE running speed sensor. This is intended for Zwift Running; interoperability with Zwift has **not yet been tested on hardware**. Zwift documents support for BLE footpods and speed sensors, but does not guarantee compatibility with this implementation. See [Zwift running hardware](https://support.zwift.com/en_us/compatible-running-hardware-SycvahzDB) and [running pairing instructions](https://support.zwift.com/en_us/connecting-your-devices-for-running-ry2NdSw9B).

## Metrics and lifecycle

Running speed in m/s is rowing speed × `runningSpeedMultiplier` (default **0.75**, inclusive range **0.1–5.0**, finite values only). Rowing speed uses the same calculated distance and revolution time as the existing FTMS pace calculation: distance difference in centimetres × 10,000 / time difference in microseconds. The rowing engine, calibration and power calculation are unchanged. There is no separate power-to-speed model or existing smoothed speed field to reuse.

At multiplier 1.0, 2:30/500 m rowing corresponds to 3.333333 m/s, 12 km/h, or 5:00/km running. The 0.75 default reduces a previously observed 3:40/km pace at multiplier 1.0 to about 4:53/km at the same rowing effort. This is a relative adjustment, not a guarantee of pace at every effort. The multiplier affects only RSC speed and virtual cadence; recorded rowing distance remains rowing distance.

Cadence is synthetic: round `clamp(130 + 12 × runningSpeed_m/s, 130, 200)` steps/min while moving, and zero while stationary. This gives 170 steps/min at 12 km/h and does not expose rowing stroke rate. It is a simple visual mapping, not a physiological measurement.

Speed is the time-weighted average of calculated distance over the latest six seconds of rowing time. The window grows from the first two progressing samples at startup and after reset, and interpolates its oldest interval for irregular update times. This reduces drive/recovery speed swings. Inactivity clears the window so a resumed workout does not inherit old speed. Duplicate samples retain speed during normal recovery. After no distance/time progress for the configured sensor setting `rowingStoppedThresholdPeriod` (microseconds, converted to milliseconds; its compile-time macro `ROWING_STOPPED_THRESHOLD_PERIOD` is in milliseconds), speed and cadence become zero. The first regular notification after the deadline reports zero; the existing controller continues sending valid stationary notifications while subscribed (its periodic fallback is approximately once per second). A decreasing distance/time or invalid distance clears the speed baseline. Negative/nonfinite speeds produce zeros; speed is rounded to the nearest 1/256 m/s and saturated at the unsigned 16-bit limit. Cadence is also zero when speed rounds to zero.

Speed tracking continues without subscribers, including during BLE disconnection, so reconnecting while stationary reports zero. The existing firmware has no separate workout pause/end API; stopping rowing is detected through inactivity. Pausing an external application alone does not stop sensor transmission while rowing continues. During a flywheel coast, advancing calculated distance remains movement; timeout starts at the last progress sample. No samples are replayed after reconnect.

## GATT

The primary service `0x1814` is advertised with Running/Walking Sensor appearance `0x0440`. RSC Measurement `0x2A53` is Notify, with NimBLE managing its CCCD `0x2902`. RSC Feature `0x2A54` is Read, two bytes `00 00`. The four-byte measurement is flags `00`, unsigned speed low byte, speed high byte, unsigned cadence. For 3.333333 m/s and cadence 170 it is **`00 55 03 AA`**.

Stride length, total distance, walking/running status, sensor calibration and multiple sensor locations are unsupported; all feature and measurement flags remain zero. Sensor Location and SC Control Point are omitted. Optional total distance is deliberately omitted: scaled virtual distance and the required cumulative-value procedure would add state and control handling beyond the basic speed sensor. The [Bluetooth SIG RSC specification](https://www.bluetooth.com/specifications/specs/running-speed-and-cadence-service-1-0/) defines the characteristic requirements; the implementation has not undergone SIG qualification testing.

## Configuration

Mode identifiers remain CPS **0**, CSC **1**, FTMS **2**; RSC is **3**. The Settings Service and its control point remain available in every mode. Mode and multiplier persist in Preferences across restarts, including firmware upgrades from versions without RSC. A missing or invalid saved multiplier loads as 0.75. Explicitly saved values, including 1.0, are preserved when upgrading.

Until the separate WebGUI is updated, use nRF Connect:

1. Connect to the monitor. Find Settings Service `56892de1-7068-4b5a-acaa-473d97b02206` and subscribe to indications on Settings Control Point `51ba0a00-8853-477c-bf43-6a09c36aac9f`.
2. Use Write Without Response with hex **`12 03`** to that control point to select RSC. The device saves the mode and restarts, following the existing mode-switch behaviour. Reconnect and rediscover services; clear the client GATT cache if needed. To return to CPS/CSC/FTMS write `12 00` / `12 01` / `12 02`.
3. Set the multiplier with command **`19`** (decimal opcode 25), followed by an IEEE-754 float32 in little-endian order: **`19 00 00 40 3F`** sets 0.75; **`19 00 00 80 3F`** sets 1.0; **`19 00 00 C0 3F`** sets 1.5. Success indication is `20 19 01`; invalid length/value returns `20 19 03`. Changes take effect on the next measurement without restarting, regardless of `ENABLE_RUNTIME_SETTINGS`.
4. Read `23e3ad4b-5d5b-4c72-964f-2adbbf249a57` under Settings Service to retrieve the current multiplier as four little-endian float32 bytes. Existing Settings and Stroke Detection Settings payloads are unchanged. The ordinary settings notification signals a change; reread the multiplier characteristic for its value.

For a fresh installation, `DEFAULT_BLE_SERVICE` can also be set to `BleServiceFlag::RscService`. A previously saved mode overrides this compile-time default.

## Manual hardware validation

1. Flash the ESP32-S3 Zero build (`pio run -e oldDanube-esp32s3-zero -t upload`). Select RSC as above, reboot and confirm persistence. Check advertising contains `1814`, then inspect the GATT properties, feature bytes and measurement CCCD in nRF Connect.
2. Enable measurement notifications. At rest expect `00 00 00 00`. Row steadily at approximately 2:30/500 m with multiplier 1.0; expect speed near `55 03` and cadence near `AA`. Verify normal stroke recovery does not briefly zero the speed. Change multiplier to 1.5 and check approximately 18 km/h at the same rowing speed.
3. Stop rowing, allow the flywheel to coast to rest, then wait for the configured inactivity timeout plus one notification interval. Verify repeated `00 00 00 00` notifications. Disconnect/reconnect while stopped and while moving; confirm current data without stale motion. Restart the monitor and check a stationary startup.
4. Disconnect nRF Connect, open Zwift, select **Run**, open **Run Speed**, and select the monitor (normally with an `(RSC)` name suffix). Pair it for cadence too if offered. Verify the in-game speed is near 12 km/h for the example and the avatar stops after rowing/coasting stops and the timeout expires. Repeat after reconnect. Record Zwift version, host platform and observed results before claiming interoperability.
5. Check simultaneous WebGUI and Zwift connections with an updated GUI, including configuration and OTA service discovery. The firmware retains its existing two-client connection management and custom services.

There is no treadmill control, FTMS Treadmill service or incline simulation. Speed is virtual and cadence is synthetic. Optional distance is absent, so clients derive running distance from speed. Slow stroke cycles longer than the configured inactivity threshold can report zero; choose a threshold longer than normal recovery. Hardware notification timing, client caching, dual-client operation and actual Zwift pairing still require the validation above.

## Separate WebGUI repository changes

[ESPRowingMonitor-WebGUI](https://github.com/Abasz/ESPRowingMonitor-WebGUI/) is maintained separately and has not been modified here. Its follow-up changes are:

- Add RSC = 3 to mode selection, labels and validation; retain existing numeric values.
- Include `0x1814` in WebBluetooth device filters and optional services so RSC-mode devices are discoverable. Request the existing custom services as before.
- Decode RSC speed (uint16 little-endian / 256 m/s) and cadence independently from rowing metrics; never treat virtual cadence as rowing stroke rate.
- Add a multiplier input (default 1.0, range 0.1–5.0), read the new characteristic and encode command 25 as documented above. Reread after ordinary settings notifications. Feature-detect the characteristic for older firmware.
- Preserve the existing settings payload decoders, service-switch restart/reconnect handling, extended rowing metrics and OTA flow. Label RSC/Zwift Running as requiring interoperability validation until tested.

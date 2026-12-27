# WaterRower A1 Retrofit — Hosyond 2.8" ESP32 (`E32R28T`)

Self-contained rowing monitor retrofit for a **WaterRower A1 (Hybrid Monorail)** built on top of [`ESPRowingMonitor`](https://github.com/Abasz/ESPRowingMonitor), adding a local **vertical (`240 × 320`)** TFT dashboard alongside native BLE (**FTMS / CPS / PM5**).

- **Branch:** `waterrower-a1-e32r28t`
- **Board profile:** [`src/profiles/e32r28t.board-profile.h`](../../src/profiles/e32r28t.board-profile.h)
- **Rower profile:** [`src/profiles/waterrowerA1.rower-profile.h`](../../src/profiles/waterrowerA1.rower-profile.h)
- **PlatformIO env:** `waterrowerA1-e32r28t`

---

## Boards Evaluated

| Board | Role | Details |
|---|---|---|
| **Hosyond 2.8" ESP32 Display** *(single micro-USB, `E32R28T`-layout)* | **Active target** | Probed on `/dev/ttyUSB0`: **`ESP32-D0WD-V3`** (rev `v3.1`), dual-core 240 MHz, 40 MHz crystal, **4 MB flash** (`c4:6016`, 3.3 V), CH340 USB-serial (`1a86:7523`), MAC `20:9b:a9:87:8c:3c`. 2.8" 240×320 TFT + resistive touch. |
| **Elegoo ESP-WROOM-32 (Type-C)** | Backup / PoC | Dual-core ESP32; kept as a headless BLE spare if needed. |
| **Seeed Studio XIAO ESP32-C3** | Ruled out | Single-core RISC-V without hardware FPU; `ESPRowingMonitor` pins BLE to Core 0 and runs floating-point physics on Core 1. |

---

## Pinout & Wiring

### Verified Rear Breakout Plugs (Read From Silkscreen)

| Plug | Pins | Usage in This Project |
|---|---|---|
| **Expansion plug (4-pin)** | `GND` \| `empty` \| `IO35` \| `3.3V` | **Used for reed switch sensor** (single-plug harness) |
| **`SPI` plug (4-pin)** | `IO23 (MOSI)` \| `IO19 (MISO)` \| `IO18 (SCK)` \| `IO27 (CS)` | Unused (shared VSPI bus with microSD slot) |

### WaterRower A1 Sensor Wiring (Single Plug)

The WaterRower A1 uses a passive **2-wire reed switch** triggered by a **6-magnet** clutch ring (all 6 magnets currently installed).

```text
3.3V ──[ 10 kΩ resistor ]──┬── IO35 (RTC_GPIO5, input-only)
                           │
                    [ Reed Switch ]
                           │
GND  ──────────────────────┘
```

- **Open switch:** external 10 kΩ resistor pulls `IO35` to `3.3V` (`HIGH`).
- **Closed switch (magnet passes):** pulls `IO35` to `GND` (`LOW`, ~0.33 mA) → triggers `FALLING` interrupt.
- **Deep sleep wake:** `IO35` is `RTC_GPIO5`, so ESP32 `ext0` wake-on-row works without extra wiring.
- **Firmware note:** `GPIO_NUM_35` is input-only with no internal pull-up; `flywheel.service.cpp` and `power-manager.service.cpp` check `GPIO_IS_VALID_OUTPUT_GPIO(...)` so they select `INPUT` instead of `INPUT_PULLUP` and skip `rtc_gpio_pullup_en(...)` on input-only pins.
- **Upgrade path:** If switching to a 3-wire Hall sensor (e.g., A3144) later, the exact same `GND / IO35 / 3.3V` plug already provides all three lines.

### Onboard Peripherals (`E32R28T` Standard — Verify During Bring-Up)

| Peripheral | Signals / GPIOs | Status |
|---|---|---|
| **TFT Display (`ILI9341` expected)** | `MOSI=13`, `MISO=12`, `SCLK=14`, `CS=15`, `DC=2`, `RST=EN`, `BL=21` | Pending display test |
| **Resistive Touch (`XPT2046` expected)** | `CLK=25`, `DIN=32`, `DO=39`, `CS=33`, `IRQ=36` | Pending touch test |
| **MicroSD Slot** | `MOSI=23`, `MISO=19`, `SCK=18`, `CS=5` | Disabled for now (`SD_CARD_CHIP_SELECT_PIN = GPIO_NUM_NC`) |
| **Onboard RGB LED** | `R=4`, `G=16`, `B=17` (active-low) | Disabled for now (`LED_PIN = GPIO_NUM_NC`) |
| **Onboard LDR (Light Sensor)** | `IO34` | Do not use for battery sensing (`BATTERY_PIN_NUMBER = GPIO_NUM_NC`) |

---

## Display Orientation & Planned Portrait UI (`240 × 320`)

The display will be mounted and rendered in **vertical (portrait) mode: `240 × 320`**.

Planned Concept2 PM5-style layout (rendered from a Core 0 FreeRTOS task reading `strokeController.getAllData()`, keeping Core 1 dedicated to interrupts and physics):

```text
┌──────────────────────┐  240 px wide
│   500m Split (lg)    │  Primary banner (e.g. 2:04.5)
├──────────┬───────────┤
│  Watts   │    SPM    │  Row 2
├──────────┼───────────┤
│ Dist (m) │   Time    │  Row 3
├──────────┴───────────┤
│   Live Force Curve   │  Drive handle force plot
├──────────────────────┤
│   [ Reset ]  [BLE]   │  Touch reset + BLE status strip
└──────────────────────┘  320 px tall
```

---

## Development Setup & Commands

- **Host environment:** Linux with `dialout` group enabled; USB path `/dev/serial/by-id/usb-1a86_USB_Serial-if00-port0` (`/dev/ttyUSB0`).
- **PlatformIO Core:** `6.2.0`, installed via `uv tool install --python 3.12 platformio` *(avoids system/Homebrew Python 3.14/3.15 compatibility issues)*.
- **Upstream platform:** `pioarduino/platform-espressif32#55.03.311` with `-std=gnu++26` (`CONFIG_BT_NIMBLE_PINNED_TO_CORE=0`).

```bash
# Build
pio run -e waterrowerA1-e32r28t

# Flash
pio run -e waterrowerA1-e32r28t -t upload --upload-port /dev/serial/by-id/usb-1a86_USB_Serial-if00-port0

# Serial monitor
pio device monitor --port /dev/serial/by-id/usb-1a86_USB_Serial-if00-port0 --baud 115200
```

---

## Decisions Log

| # | Decision | Rationale |
|---|---|---|
| 1 | **Target Hosyond 2.8" ESP32 (`E32R28T`-layout)** over Raspberry Pi / S4 / SmartRow | Instant boot, low power, native BLE, integrated 2.8" display + touch, matches A1 housing retrofit. |
| 2 | **Rule out XIAO ESP32-C3** | Single-core RISC-V, no hardware FPU; unsuitable for `ESPRowingMonitor`'s dual-core pinned BLE + FP physics. |
| 3 | **Keep `ESPRowingMonitor` + PlatformIO Core CLI in Antigravity** | Avoids VS Code / Microsoft C/C++ extension friction while building/flashing directly from CLI. |
| 4 | **Install PlatformIO via `uv` with Python 3.12** | Host default `python3` is Homebrew Python 3.15.3; Python 3.12 isolates PlatformIO dependencies cleanly. |
| 5 | **Use `IO35` + `GND` + `3.3V` with external 10 kΩ pull-up** | Keeps the entire sensor harness on a single 4-pin plug, leaves the `SPI` header untouched, preserves `RTC_GPIO5` wake-on-row, and is ready for a 3-wire Hall sensor upgrade. |
| 6 | **Guard `INPUT_PULLUP` / `rtc_gpio_pullup_en` with `GPIO_IS_VALID_OUTPUT_GPIO`** | Input-only ESP32 GPIOs (34–39) have no internal pull-up; avoids misleading/invalid pull-up calls while preserving behavior for all existing boards. |
| 7 | **Set `BATTERY_PIN_NUMBER = GPIO_NUM_NC`** | `generic.board-profile.h` defaults to `GPIO_NUM_34`, which is connected to the onboard LDR on CYD/`E32R28T` boards. |
| 8 | **Configure 6 magnets (`IMPULSES_PER_REVOLUTION = 6`)** | All 6 magnets are now installed on the WaterRower A1 clutch ring. |
| 9 | **Enable `ENABLE_RUNTIME_SETTINGS = true` with wide drag bounds** | Lets us calibrate `FLYWHEEL_INERTIA`, `SPROCKET_RADIUS`, `ROTATION_DEBOUNCE_TIME_MIN`, and drag thresholds live via WebGUI before locking values in. |
| 10 | **Portrait (`240 × 320`) screen orientation** | Matches intended vertical mounting on the WaterRower A1 footboard. |
| 11 | **Core 0 display task, Core 1 physics/interrupts** *(upcoming)* | Keeps sensor timing jitter-free; BLE (`NimBLE`) is already pinned to Core 0. |

---

## Next Steps

- [x] Verify serial flashing access and probe ESP32 chip (`ESP32-D0WD-V3`, 4 MB flash)
- [x] Create `waterrower-a1-e32r28t` branch, board profile, and WaterRower A1 starter rower profile
- [x] Guard input-only sensor pin handling (`GPIO_NUM_35`)
- [x] Flash base `waterrowerA1-e32r28t` firmware and verify clean boot + live BLE advertisement (`WaterRower A1`, `20:9B:A9:87:8C:3E`; serial logs silent by default via `DEFAULT_CPS_LOGGING_LEVEL`)
- [ ] Smoke-test WebGUI connection in [ESPRowingMonitor-WebGUI](https://abasz.github.io/ESPRowingMonitor-WebGUI/) (optional before display bring-up)
- [ ] Bring up and verify display (`ILI9341` vs `ST7789`, rotation for portrait `240 × 320`, color inversion, backlight `IO21`) and `XPT2046` touch
- [ ] Implement Core 0 portrait dashboard task (500m split, watts, SPM, distance, time, live force curve, touch reset)
- [ ] Wire sensor onto WaterRower A1, log real strokes, and calibrate `FLYWHEEL_INERTIA`, `SPROCKET_RADIUS`, drag bounds, and debounce
- [ ] Design/print vertical A1 footboard enclosure

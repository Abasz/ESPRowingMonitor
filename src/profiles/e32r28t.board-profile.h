#pragma once

#include "../peripherals/bluetooth/ble.enums.h"
#include "../utils/enums.h"

// NOLINTBEGIN(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)

// Board: Hosyond 2.8" ESP32 Display (LCDWiki E32R28T-layout, single micro-USB)
// Chip probed: ESP32-D0WD-V3 (rev v3.1), 4MB flash, 40MHz crystal, CH340 USB-serial
// See docs/waterrower-a1/README.md for full pinout and wiring notes.

// General settings
#define BAUD_RATE BaudRates::Baud115200
#define BLE_SIGNAL_STRENGTH BleSignalStrength::MaxPower
#define SUPPORT_SD_CARD_LOGGING false

// LED settings
// Note: onboard RGB LED uses active-low GPIOs 4 (R), 16 (G), 17 (B) on standard E32R28T.
#define LED_BLINK_FREQUENCY 1'000
#define LED_PIN GPIO_NUM_NC
#define IS_RGB false

// Hardware settings
// Single 4-pin rear expansion plug (GND, empty, IO35, 3.3V):
// - Reed switch wired between IO35 and GND
// - External 10 kOhm pull-up resistor wired between IO35 and 3.3V
// IO35 is input-only (no internal pull-up) and RTC-capable (RTC_GPIO5) for ext0 deep-sleep wake.
#define SENSOR_PIN_NUMBER GPIO_NUM_35
#define SENSOR_ON_SWITCH_PIN_NUMBER GPIO_NUM_NC
#define WAKEUP_SENSOR_PIN_NUMBER GPIO_NUM_NC
#define SD_CARD_CHIP_SELECT_PIN GPIO_NUM_NC // Onboard microSD slot CS is GPIO_NUM_5 if enabled later

// Device power management settings
// IMPORTANT: GPIO_NUM_34 is wired to the onboard LDR light sensor, not a battery divider.
#define BATTERY_PIN_NUMBER GPIO_NUM_NC
#define VOLTAGE_DIVIDER_RATIO 2
#define BATTERY_VOLTAGE_MIN 3.3
#define BATTERY_VOLTAGE_MAX 4.00
#define BATTERY_LEVEL_ARRAY_LENGTH 5
#define INITIAL_BATTERY_LEVEL_MEASUREMENT_COUNT 10
#define BATTERY_MEASUREMENT_FREQUENCY 10
#define DEEP_SLEEP_TIMEOUT 2

// NOLINTEND(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)

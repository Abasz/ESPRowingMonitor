#pragma once

#include <climits>

#include "soc/gpio_num.h"

#include "Arduino.h"
#include "ArduinoLog.h"

#include "../peripherals/bluetooth/ble.enums.h"
#include "./enums.h"
#include "./macros.h"
#include "./settings.model.h"

class Configurations
{
    static constexpr std::array<char, 8> firmwareDateData = getCompileDate();

public:
    Configurations() = delete;

    using precision = PRECISION;

    static constexpr unsigned char maxConnectionCount = 2;
    static constexpr unsigned short minBleUpdateInterval = MIN_BLE_UPDATE_INTERVAL;

    static constexpr bool logCalibration = LOG_CALIBRATION;
    static constexpr ArduinoLogLevel defaultLogLevel = DEFAULT_CPS_LOGGING_LEVEL;
    static constexpr bool supportSdCardLogging = SUPPORT_SD_CARD_LOGGING;

    static constexpr bool isRuntimeSettingsEnabled = ENABLE_RUNTIME_SETTINGS;
    static constexpr bool isDebounceFilterEnabled = ENABLE_DEBOUNCE_FILTER;

    // Bluetooth Settings
    static constexpr BleServiceFlag defaultBleServiceFlag = DEFAULT_BLE_SERVICE;
    static constexpr bool hasExtendedBleMetrics = HAS_BLE_EXTENDED_METRICS;
    static constexpr bool enableBluetoothDeltaTimeLogging = ENABLE_BLUETOOTH_DELTA_TIME_LOGGING;
    static constexpr BleSignalStrength bleSignalStrength = BLE_SIGNAL_STRENGTH;

    static constexpr bool addBleServiceStringToName = ADD_BLE_SERVICE_TO_DEVICE_NAME;
    static constexpr bool enableSerialInDeviceName = ADD_SERIAL_TO_DEVICE_NAME;
    static constexpr std::string_view deviceName = TOSTRING(DEVICE_NAME);
    static constexpr std::string_view modelNumber = TOSTRING(MODEL_NUMBER);
    static constexpr std::string_view serialNumber = SERIAL_NUMBER;
    static constexpr std::string_view firmwareVersion = std::string_view(firmwareDateData.data(), firmwareDateData.size());
    static constexpr std::string_view hardwareRevision = getHardwareRevision();

    // Hardware settings
    static constexpr BaudRates baudRate = BAUD_RATE;

    static constexpr gpio_num_t sdCardChipSelectPin = SD_CARD_CHIP_SELECT_PIN;
    static constexpr gpio_num_t sensorPinNumber = SENSOR_PIN_NUMBER;
    static constexpr gpio_num_t wakeupPinNumber = WAKEUP_SENSOR_PIN_NUMBER;
    static constexpr bool hasWakeupPinNumber = wakeupPinNumber != GPIO_NUM_NC;
    static constexpr gpio_num_t sensorOnSwitchPinNumber = SENSOR_ON_SWITCH_PIN_NUMBER;
    static constexpr bool hasSensorOnSwitchPinNumber = sensorOnSwitchPinNumber != GPIO_NUM_NC;

    static constexpr unsigned short ledBlinkFrequency = LED_BLINK_FREQUENCY;
    static constexpr gpio_num_t ledPin = static_cast<gpio_num_t>(LED_PIN);
    // NOLINTNEXTLINE(bugprone-branch-clone,readability-simplify-boolean-expr)
    static constexpr bool isRgb = ledPin == GPIO_NUM_NC ? false : IS_RGB;
    static constexpr EOrder ledColorChannelOrder = RGB_LED_COLOR_CHANNEL_ORDER;
    static constexpr bool rmtDMAsupported = RMT_DMA_SUPPORTED;

    // Device power management settings
    static constexpr gpio_num_t batteryPinNumber = BATTERY_PIN_NUMBER;
    static constexpr float voltageDividerRatio = VOLTAGE_DIVIDER_RATIO;
    static constexpr float batteryVoltageMin = BATTERY_VOLTAGE_MIN / voltageDividerRatio;
    static constexpr float batteryVoltageMax = BATTERY_VOLTAGE_MAX / voltageDividerRatio;
    static_assert(batteryVoltageMin < batteryVoltageMax, "BATTERY_VOLTAGE_MIN should be lower than BATTERY_VOLTAGE_MAX");
    static constexpr unsigned char batteryLevelArrayLength = BATTERY_LEVEL_ARRAY_LENGTH;
    static constexpr unsigned char initialBatteryLevelMeasurementCount = INITIAL_BATTERY_LEVEL_MEASUREMENT_COUNT;
    static constexpr unsigned int batteryMeasurementFrequency = BATTERY_MEASUREMENT_FREQUENCY * 60 * 1'000;
    static constexpr unsigned int deepSleepTimeout = DEEP_SLEEP_TIMEOUT * 60 * 1'000;

    static constexpr unsigned short defaultAllocationCapacity = RowerProfile::Defaults::minimumRecoveryTime / RowerProfile::Defaults::rotationDebounceTimeMin;
};
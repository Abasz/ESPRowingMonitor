#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

#include "driver/gpio.h"
#include "driver/mcpwm_cap.h"
#include "esp_check.h"
#include "esp_err.h"
#include "esp_mac.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "soc/soc.h"

#include "Arduino.h"

#include "globals.h"

#include "./utils/capture-clock.h"
#include "./utils/configuration.h"

Preferences preferences;

EEPROMService eepromService(preferences);
OtaUpdaterService otaService;
LedService ledService;
PowerManagerService powerManagerService(ledService);

FlywheelService flywheelService;
StrokeService strokeService;

SdCardService sdCardService;
BatteryBleService batteryBleService;
DeviceInfoBleService deviceInfoBleService;
OtaBleService otaBleService(otaService);
SettingsBleService settingsBleService(sdCardService, eepromService);
BaseMetricsBleService baseMetricsBleService(settingsBleService, eepromService);
ExtendedMetricBleService extendedMetricsBleService;
ConnectionManagerCallbacks connectionManagerCallbacks;

BluetoothController bleController(eepromService, otaService, settingsBleService, batteryBleService, deviceInfoBleService, otaBleService, baseMetricsBleService, extendedMetricsBleService, connectionManagerCallbacks);

PeripheralsController peripheralController(bleController, sdCardService, eepromService, ledService);
StrokeController strokeController(strokeService, flywheelService, eepromService);
PowerManagerController powerManagerController(powerManagerService);

namespace
{
    CaptureClock captureClock;
    mcpwm_cap_channel_handle_t rotationCaptureChannel = nullptr;
    bool isRotationCaptureEnabled = false;

    bool onRotationCapture(mcpwm_cap_channel_handle_t /* channel */, const mcpwm_capture_event_data_t *const eventData, void * /* userData */)
    {
        const auto now = captureClock.toMicros(eventData->cap_value, static_cast<unsigned long long>(esp_timer_get_time()));
        flywheelService.processRotation(static_cast<unsigned long>(now));

        return false;
    }
}

void setupRotationCapture()
{
    static_assert(APB_CLK_FREQ == CaptureClock::resolutionHz, "Capture clock resolution must match the APB clock");

    mcpwm_cap_timer_handle_t captureTimer = nullptr;
    const mcpwm_capture_timer_config_t timerConfig{
        .group_id = 0,
        .clk_src = MCPWM_CAPTURE_CLK_SRC_APB,
    };
    ESP_ERROR_CHECK(mcpwm_new_capture_timer(&timerConfig, &captureTimer));

    // This is an out-parameter, so the pointer type must match the driver's uint32_t exactly, because pointers don't convert. Need this to be fixed length type to keep all toolchains happy
    std::uint32_t resolutionHz = 0U;
    ESP_ERROR_CHECK(mcpwm_capture_timer_get_resolution(captureTimer, &resolutionHz));
    ESP_ERROR_CHECK(resolutionHz == CaptureClock::resolutionHz ? ESP_OK : ESP_ERR_INVALID_STATE);

    const mcpwm_capture_channel_config_t channelConfig{
        .gpio_num = Configurations::sensorPinNumber,
        .prescale = 1U,
        .flags = {.neg_edge = 1U},
    };
    ESP_ERROR_CHECK(mcpwm_new_capture_channel(captureTimer, &channelConfig, &rotationCaptureChannel));
    if constexpr (GPIO_IS_VALID_OUTPUT_GPIO(Configurations::sensorPinNumber))
    {
        ESP_ERROR_CHECK(gpio_pullup_en(Configurations::sensorPinNumber));
    }

    const mcpwm_capture_event_callbacks_t callbacks{
        .on_cap = onRotationCapture,
    };
    ESP_ERROR_CHECK(mcpwm_capture_channel_register_event_callbacks(rotationCaptureChannel, &callbacks, nullptr));

    ESP_ERROR_CHECK(mcpwm_capture_timer_enable(captureTimer));
    ESP_ERROR_CHECK(mcpwm_capture_timer_start(captureTimer));
}

void attachRotationInterrupt()
{
    if (isRotationCaptureEnabled)
    {
        return;
    }

    ESP_ERROR_CHECK(mcpwm_capture_channel_enable(rotationCaptureChannel));
    isRotationCaptureEnabled = true;
}

void detachRotationInterrupt()
{
    if (!isRotationCaptureEnabled)
    {
        return;
    }

    ESP_ERROR_CHECK(mcpwm_capture_channel_disable(rotationCaptureChannel));
    isRotationCaptureEnabled = false;
}

void restartWithDelay(const unsigned long delayMs)
{
    const esp_timer_create_args_t restartTimerArguments{
        .callback = [](void * /* arg */)
        { esp_restart(); },
        .name = "restart",
    };

    esp_timer_handle_t restartTimer = nullptr;
    ESP_ERROR_CHECK(esp_timer_create(&restartTimerArguments, &restartTimer));
    ESP_ERROR_CHECK(esp_timer_start_once(restartTimer, delayMs * 1'000ULL));
}

void printPrefix(Print *const _logOutput, const int logLevel)
{
    printTimestamp(_logOutput);
}

void printTimestamp(Print *const _logOutput)
{
    const unsigned long msecs = micros();
    const unsigned long secs = msecs / msecsPerSec;
    const unsigned long microSeconds = msecs % msecsPerSec;
    const unsigned long seconds = secs % secsPerMin;
    const unsigned long minutes = (secs / secsPerMin) % secsPerMin;
    const unsigned long hours = (secs % secsPerDay) / secsPerHour;

    std::array<char, 20> timestamp{};
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
    std::snprintf(timestamp.data(), timestamp.size(), "%02lu:%02lu:%02lu.%06lu ", hours, minutes, seconds, microSeconds);
    _logOutput->print(timestamp.data());
}

std::string generateSerial()
{
    const unsigned char macAddressLength = 6U;
    std::array<unsigned char, macAddressLength> mac{};

    const esp_err_t err = esp_read_mac(mac.data(), ESP_MAC_BT);
    if (err != ESP_OK)
    {
        Log.errorln("Failed to read MAC address: %d - (%s)", err, esp_err_to_name(err));

        return "000000";
    }

    std::string serial;
    serial.resize(generatedSerialLength);

    // Most efficient way to format without memory size issue with <format> header
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
    std::snprintf(serial.data(), generatedSerialLength + 1,
             "%02X%02X%02X",
             mac.at(3), mac.at(4), mac.at(5));

    return serial;
}
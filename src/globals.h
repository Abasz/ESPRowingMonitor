#pragma once

#include <string>
#include <type_traits>

#include "Arduino.h"
#include "Preferences.h"

#include "./peripherals/bluetooth/ble-services/base-metrics.service.h"
#include "./peripherals/bluetooth/ble-services/battery.service.h"
#include "./peripherals/bluetooth/ble-services/device-info.service.h"
#include "./peripherals/bluetooth/ble-services/extended-metrics.service.h"
#include "./peripherals/bluetooth/ble-services/ota.service.h"
#include "./peripherals/bluetooth/ble-services/settings.service.h"
#include "./peripherals/bluetooth/bluetooth.controller.h"
#include "./peripherals/bluetooth/callbacks/connection-manager.callbacks.h"
#include "./peripherals/led/led.service.h"
#include "./peripherals/peripherals.controller.h"
#include "./peripherals/sd-card/sd-card.service.h"
#include "./rower/flywheel.service.h"
#include "./rower/stroke.controller.h"
#include "./rower/stroke.service.h"
#include "./utils/EEPROM/EEPROM.service.h"
#include "./utils/ota-updater/ota-updater.service.h"
#include "./utils/power-manager/power-manager.controller.h"
#include "./utils/power-manager/power-manager.service.h"

static constexpr unsigned long msecsPerSec = 1'000'000;
static constexpr unsigned long secsPerMin = 60;
static constexpr unsigned long secsPerHour = 3'600;
static constexpr unsigned long secsPerDay = 86'400;
static constexpr unsigned char generatedSerialLength = 6U;

extern Preferences preferences;
extern EEPROMService eepromService;
extern OtaUpdaterService otaService;
extern LedService ledService;
extern PowerManagerService powerManagerService;
extern PowerManagerController powerManagerController;

extern FlywheelService flywheelService;
extern StrokeService strokeService;
extern StrokeController strokeController;

extern SettingsBleService settingsBleService;
extern BatteryBleService batteryBleService;
extern DeviceInfoBleService deviceInfoBleService;
extern OtaBleService otaBleService;
extern BaseMetricsBleService baseMetricsBleService;
extern ExtendedMetricBleService extendedMetricsBleService;
extern ConnectionManagerCallbacks connectionManagerCallbacks;
extern SdCardService sdCardService;

extern BluetoothController bleController;

extern PeripheralsController peripheralController;

void setupRotationCapture();
void attachRotationInterrupt();
void detachRotationInterrupt();

void restartWithDelay(unsigned long millis = 0);

void printPrefix(Print *_logOutput, int logLevel);
void printTimestamp(Print *_logOutput);

std::string generateSerial();

consteval bool isOdd(unsigned long number)
{
    return number % 2 != 0;
};

template <typename T>
    requires std::is_arithmetic_v<T>
constexpr bool
isInBounds(const T &value, const T &lower, const T &upper)
{
    return value >= lower && value <= upper;
}
#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>

#include "esp_system.h"
#include "soc/gpio_num.h"

#include "Arduino.h"
#include "ArduinoLog.h"
#include "NimBLEDevice.h"

#include "globals.h"

#include "./bluetooth.controller.h"

#include "../../rower/stroke.model.h"
#include "../../utils/EEPROM/EEPROM.service.interface.h"
#include "../../utils/configuration.h"
#include "../../utils/enums.h"
#include "../../utils/macros.h"
#include "../../utils/ota-updater/ota-updater.service.interface.h"
#include "./ble-metrics.model.h"
#include "./ble-services/base-metrics.service.interface.h"
#include "./ble-services/battery.service.interface.h"
#include "./ble-services/device-info.service.interface.h"
#include "./ble-services/extended-metrics.service.interface.h"
#include "./ble-services/ota.service.interface.h"
#include "./ble-services/settings.service.interface.h"
#include "./ble.enums.h"
#include "./callbacks/connection-manager.callbacks.interface.h"

namespace
{
    constexpr std::array bleServiceFlags{BleServiceFlag::CpsService, BleServiceFlag::CscService, BleServiceFlag::FtmsService};

    [[nodiscard]] constexpr std::string_view bleServiceNameSuffix(const BleServiceFlag serviceFlag)
    {
        switch (serviceFlag)
        {
        case BleServiceFlag::CpsService:
            return CommonBleFlags::cpsNameSuffix;
        case BleServiceFlag::CscService:
            return CommonBleFlags::cscNameSuffix;
        case BleServiceFlag::FtmsService:
            return CommonBleFlags::ftmsNameSuffix;
        }
        std::unreachable();
    }

    [[nodiscard]] constexpr unsigned char advertisementNameBudget(const BleServiceFlag serviceFlag)
    {
        switch (serviceFlag)
        {
        case BleServiceFlag::CpsService:
        case BleServiceFlag::CscService:
            return AdvertisementPayload::cyclingNameBudget;
        case BleServiceFlag::FtmsService:
            return AdvertisementPayload::ftmsNameBudget;
        }
        std::unreachable();
    }

    [[nodiscard]] constexpr std::size_t maxDeviceNameLength(const BleServiceFlag serviceFlag)
    {
        const std::size_t serialLength = Configurations::serialNumber.empty() ? generatedSerialLength : Configurations::serialNumber.size();

        return Configurations::deviceName.size() +
               (Configurations::enableSerialInDeviceName ? CommonBleFlags::serialSeparator.size() + serialLength : 0U) +
               (Configurations::addBleServiceStringToName ? bleServiceNameSuffix(serviceFlag).size() : 0U);
    }

    static_assert(std::ranges::all_of(bleServiceFlags, [](const BleServiceFlag serviceFlag)
                                      { return maxDeviceNameLength(serviceFlag) <= AdvertisementPayload::maxNameSize; }),
                  "Device name \"" TOSTRING(DEVICE_NAME) "\" with the serial and the BLE service suffix does not fit the BLE device name field (see docs/settings.md#device_name), please shorten DEVICE_NAME or disable ADD_SERIAL_TO_DEVICE_NAME or ADD_BLE_SERVICE_TO_DEVICE_NAME");

    [[maybe_unused]] constexpr bool doesDeviceNameOverflowAdvertisement = std::ranges::any_of(bleServiceFlags, [](const BleServiceFlag serviceFlag)
                                                                                              { return maxDeviceNameLength(serviceFlag) > advertisementNameBudget(serviceFlag); });

#if !defined(UNIT_TEST)
    template <bool doesNameOverflow>
    consteval bool warnIfDeviceNameOverflowsAdvertisement()
    {
        return true;
    }

    template <>
    [[deprecated("The device name does not fit the BLE advertisement packet in at least one BLE service mode (see docs/settings.md#device_name), so it is sent in the scan response and scanners that do not request one only see the name after connecting. To keep it in the advertisement, shorten DEVICE_NAME or disable ADD_SERIAL_TO_DEVICE_NAME or ADD_BLE_SERVICE_TO_DEVICE_NAME")]] consteval bool warnIfDeviceNameOverflowsAdvertisement<true>()
    {
        return true;
    }

    // Instantiating the deprecated specialisation will emit a compile-time warning that depends on string lengths
    [[maybe_unused]] constexpr auto isDeviceNameChecked = warnIfDeviceNameOverflowsAdvertisement<doesDeviceNameOverflowAdvertisement>();
#endif
}

BluetoothController::BluetoothController(IEEPROMService &_eepromService, IOtaUpdaterService &_otaService, ISettingsBleService &_settingsBleService, IBatteryBleService &_batteryBleService, IDeviceInfoBleService &_deviceInfoBleService, IOtaBleService &_otaBleService, IBaseMetricsBleService &_baseMetricsBleService, IExtendedMetricBleService &_extendedMetricsBleService, IConnectionManagerCallbacks &_connectionManagerCallbacks)
    : eepromService(_eepromService),
      otaService(_otaService),
      settingsBleService(_settingsBleService),
      batteryBleService(_batteryBleService),
      deviceInfoBleService(_deviceInfoBleService),
      otaBleService(_otaBleService),
      baseMetricsBleService(_baseMetricsBleService),
      extendedMetricsBleService(_extendedMetricsBleService),
      connectionManagerCallbacks(_connectionManagerCallbacks)
{
    if constexpr (Configurations::enableBluetoothDeltaTimeLogging)
    {
        const auto maxMtu = 512 / sizeof(unsigned long);
        bleDeltaTimes.reserve(maxMtu);
    }
}

void BluetoothController::update()
{
    const auto now = millis();
    const unsigned int bleUpdateInterval = 1'000;
    if (now - lastMetricsBroadcastTime > bleUpdateInterval && !baseMetricsBleService.getClientIds().empty())
    {
        baseMetricsBleService.broadcastBaseMetrics(bleData);
        lastMetricsBroadcastTime = now;
    }

    if constexpr (Configurations::enableBluetoothDeltaTimeLogging)
    {
        const auto &clientIds = extendedMetricsBleService.getDeltaTimesClientIds();
        if (now - lastDeltaTimesBroadcastTime > bleUpdateInterval && !bleDeltaTimes.empty() && !clientIds.empty())
        {
            flushBleDeltaTimes(extendedMetricsBleService.calculateMtu(clientIds));
        }
    }
}

bool BluetoothController::isAnyDeviceConnected() const
{
    return connectionManagerCallbacks.getConnectionCount() > 0;
}

void BluetoothController::setup()
{
    setupBleDevice();
    startBLEServer();
}

void BluetoothController::startBLEServer()
{
    NimBLEDevice::getAdvertising()->start();
    Log.verboseln("Waiting a client connection to notify...");
}

void BluetoothController::stopServer()
{
    NimBLEDevice::getAdvertising()->stop();
}

void BluetoothController::setupBleDevice()
{
    Log.verboseln("Initializing BLE device");

    auto deviceName = std::string(Configurations::deviceName);

    if constexpr (Configurations::enableSerialInDeviceName)
    {
        const auto serial = Configurations::serialNumber.empty() ? generateSerial() : std::string(Configurations::serialNumber);

        deviceName.append(CommonBleFlags::serialSeparator);
        deviceName.append(serial);
    }

    if constexpr (Configurations::addBleServiceStringToName)
    {
        deviceName.append(bleServiceNameSuffix(eepromService.getBleServiceFlag()));
    }

    NimBLEDevice::init(deviceName);
    NimBLEDevice::setPower(std::to_underlying(Configurations::bleSignalStrength));
    NimBLEDevice::setSecurityAuth(true, false, false);

    Log.verboseln("Setting up Server");

    auto *const pServer = NimBLEDevice::createServer();

    pServer->advertiseOnDisconnect(true);

    pServer->setCallbacks(&connectionManagerCallbacks, false);

    setupServices();
    setupAdvertisement(deviceName);
}

void BluetoothController::setupServices()
{
    Log.verboseln("Setting up BLE Services");
    auto *const server = NimBLEDevice::getServer();

    baseMetricsBleService.setup(server, eepromService.getBleServiceFlag());

    if constexpr (Configurations::hasExtendedBleMetrics)
    {
        extendedMetricsBleService.setup(server);
    }

    if constexpr (Configurations::batteryPinNumber != GPIO_NUM_NC)
    {
        batteryBleService.setup(server);
    }

    settingsBleService.setup(server);

    otaBleService.setup(server);
    otaService.begin(otaBleService.getOtaTx());

    deviceInfoBleService.setup(server);

    Log.verboseln("Starting BLE Server");

    server->start();

    if (esp_reset_reason() == ESP_RST_SW)
    {
        Log.verboseln("Indicating Service Changed to bonded clients after restart");
        server->sendServiceChangedIndication();
    }
}

void BluetoothController::setupAdvertisement(const std::string &deviceName) const
{
    auto *const pAdvertising = NimBLEDevice::getAdvertising();

    const auto serviceFlag = eepromService.getBleServiceFlag();
    if (deviceName.size() > advertisementNameBudget(serviceFlag))
    {
        Log.infoln("Device name does not fit the advertisement, sending it in the scan response");
        pAdvertising->enableScanResponse(true);
    }

    pAdvertising->setName(deviceName);

    switch (serviceFlag)
    {
    case BleServiceFlag::CpsService:
        pAdvertising->setAppearance(PSCSensorBleFlags::bleAppearanceCyclingPower);
        pAdvertising->addServiceUUID(PSCSensorBleFlags::cyclingPowerSvcUuid);

        return;

    case BleServiceFlag::CscService:
        pAdvertising->setAppearance(CSCSensorBleFlags::bleAppearanceCyclingSpeedCadence);
        pAdvertising->addServiceUUID(CSCSensorBleFlags::cyclingSpeedCadenceSvcUuid);

        return;

    case BleServiceFlag::FtmsService:
        pAdvertising->addServiceUUID(FTMSSensorBleFlags::ftmsSvcUuid);

        const std::string ftmsType{
            1U,
            FTMSTypeField::RowerSupported,
            FTMSTypeField::RowerSupported >> 8,
        };
        pAdvertising->setServiceData(FTMSSensorBleFlags::ftmsSvcUuid, ftmsType);

        return;
    }
}

void BluetoothController::notifyBattery(const unsigned char batteryLevel) const
{
    batteryBleService.setBatteryLevel(batteryLevel);
    batteryBleService.broadcastBatteryLevel();
}

void BluetoothController::notifyNewDeltaTime(const unsigned long deltaTime)
{
    const auto &clientIds = extendedMetricsBleService.getDeltaTimesClientIds();
    if (clientIds.empty())
    {
        return;
    }

    const auto mtu = extendedMetricsBleService.calculateMtu(clientIds);

    const auto minimumMtu = 100U;
    if (mtu < minimumMtu)
    {
        return;
    }

    bleDeltaTimes.push_back(deltaTime);

    if ((bleDeltaTimes.size() + 1U) * sizeof(unsigned long) > mtu - 3U)
    {
        flushBleDeltaTimes(mtu);
    }
}

void BluetoothController::notifyNewMetrics(const RowingDataModels::RowingMetrics &data)
{
    bleData = {
        .revTime = data.lastRevTime,
        .previousRevTime = bleData.revTime,
        .distance = data.distance,
        .previousDistance = bleData.distance,
        .strokeTime = data.lastStrokeTime,
        .previousStrokeTime = bleData.strokeTime,
        .strokeCount = data.strokeCount,
        .previousStrokeCount = bleData.strokeCount,
        .avgStrokePower = data.avgStrokePower,
        .dragCoefficient = data.dragCoefficient,
    };

    if constexpr (Configurations::hasExtendedBleMetrics)
    {
        const auto isHandleForcesSubscribed = !extendedMetricsBleService.getHandleForcesClientIds().empty();
        if (isHandleForcesSubscribed && !data.driveHandleForces.empty())
        {
            extendedMetricsBleService.broadcastHandleForces(data.driveHandleForces);
        }

        const auto isExtendedSubscribed = !extendedMetricsBleService.getExtendedMetricsClientIds().empty();
        if (isExtendedSubscribed)
        {
            extendedMetricsBleService.broadcastExtendedMetrics(data.avgStrokePower, data.recoveryDuration, data.driveDuration, data.dragCoefficient);
        }
    }

    const auto isBaseMetricsSubscribed = !baseMetricsBleService.getClientIds().empty();
    if (isBaseMetricsSubscribed)
    {
        baseMetricsBleService.broadcastBaseMetrics(bleData);
    }

    lastMetricsBroadcastTime = millis();
}

void BluetoothController::flushBleDeltaTimes(const unsigned short mtu = 512U)
{
    extendedMetricsBleService.broadcastDeltaTimes(bleDeltaTimes);

    std::vector<unsigned long> clear;
    clear.reserve(mtu / sizeof(unsigned long) + 1U);
    bleDeltaTimes.swap(clear);

    lastDeltaTimesBroadcastTime = millis();
}
#include <string>
#include <utility>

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
    updateRunningSpeed();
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

bool BluetoothController::isAnyDeviceConnected()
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

    auto deviceName = std::string{Configurations::deviceName};

    if constexpr (Configurations::enableSerialInDeviceName)
    {
        const auto serial = Configurations::serialNumber.empty() ? generateSerial() : std::string{Configurations::serialNumber};

        deviceName.append("-");
        deviceName.append(serial);
    }

    if constexpr (Configurations::addBleServiceStringToName)
    {
        deviceName.append(" (");

        switch (eepromService.getBleServiceFlag())
        {
        case BleServiceFlag::CscService:
            deviceName.append("CSC)");

            break;

        case BleServiceFlag::CpsService:
            deviceName.append("CPS)");

            break;

        case BleServiceFlag::RscService:
            deviceName.append("RSC)");
            break;

        case BleServiceFlag::FtmsService:
            deviceName.append("FTMS)");

            break;
        default:
            std::unreachable();
        }
    }

    NimBLEDevice::init(deviceName);
    NimBLEDevice::setPower(std::to_underlying(Configurations::bleSignalStrength));
    NimBLEDevice::setSecurityAuth(true, false, false);

    Log.verboseln("Setting up Server");

    auto *const pServer = NimBLEDevice::createServer();

    pServer->advertiseOnDisconnect(true);

    pServer->setCallbacks(&connectionManagerCallbacks);

    setupServices();
    setupAdvertisement(deviceName);
}

void BluetoothController::setupServices()
{
    isRsc = eepromService.getBleServiceFlag() == BleServiceFlag::RscService;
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
}

void BluetoothController::setupAdvertisement(const std::string &deviceName) const
{
    auto *const pAdvertising = NimBLEDevice::getAdvertising();
    pAdvertising->setName(deviceName);

    switch (eepromService.getBleServiceFlag())
    {
    case BleServiceFlag::CpsService:
        pAdvertising->setAppearance(PSCSensorBleFlags::bleAppearanceCyclingPower);
        pAdvertising->addServiceUUID(PSCSensorBleFlags::cyclingPowerSvcUuid);

        return;

    case BleServiceFlag::CscService:
        pAdvertising->setAppearance(CSCSensorBleFlags::bleAppearanceCyclingSpeedCadence);
        pAdvertising->addServiceUUID(CSCSensorBleFlags::cyclingSpeedCadenceSvcUuid);

        return;

    case BleServiceFlag::RscService:
        pAdvertising->setAppearance(RSCSensorBleFlags::bleAppearanceRunningWalkingSensor);
        pAdvertising->addServiceUUID(RSCSensorBleFlags::runningSpeedCadenceSvcUuid);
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

void BluetoothController::notifyNewDeltaTime(unsigned long deltaTime)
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

    updateRunningSpeed();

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

    vector<unsigned long> clear;
    clear.reserve(mtu / sizeof(unsigned long) + 1U);
    bleDeltaTimes.swap(clear);

    lastDeltaTimesBroadcastTime = millis();
}

void BluetoothController::updateRunningSpeed()
{
    if (isRsc)
    {
        const auto timeoutMs = eepromService.getSensorSignalSettings().rowingStoppedThresholdPeriod / 1000U;
        bleData.rowingSpeed = rscSpeed.updateSpeed(bleData.distance, bleData.revTime, millis(), timeoutMs);
    }
}

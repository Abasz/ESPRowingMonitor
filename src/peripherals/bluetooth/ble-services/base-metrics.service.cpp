#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>

#include "Arduino.h"
#include "ArduinoLog.h"
#include "NimBLEDevice.h"

#include "./base-metrics.service.h"

#include "../../../utils/enums.h"
#include "../../../utils/macros.h"
#include "../ble-metrics.model.h"
#include "../ble.enums.h"
#include "../callbacks/control-point.callbacks.h"
#include "../callbacks/subscription-manager.callbacks.h"

namespace
{
    constexpr unsigned int cscWheelTicksPerSecond = 1'024U;
    constexpr unsigned int cpsWheelTicksPerSecond = 2'048U;
    constexpr unsigned int crankTicksPerSecond = 1'024U;

    [[nodiscard]] constexpr unsigned short toBleEventTime(const unsigned long long timeUs, const unsigned int ticksPerSecond)
    {
        const auto secInMicroSec = 1'000'000ULL;

        return static_cast<unsigned short>((timeUs * ticksPerSecond + secInMicroSec / 2U) / secInMicroSec);
    }
}

BaseMetricsBleService::BaseMetricsBleService(ISettingsBleService &_settingsBleService, IEEPROMService &_eepromService) : controlPointCallbacks(_settingsBleService, _eepromService)
{
    broadcastTask = [](void *)
    {
        ASSERT_SETUP_FAILED(__CLASS_NAME__);
    };
}

NimBLEService *BaseMetricsBleService::setup(NimBLEServer *const server, const BleServiceFlag bleServiceFlag)
{

    switch (bleServiceFlag)
    {
    case BleServiceFlag::CscService:
        broadcastTask = cscTask;

        return setupCscServices(server);

    case BleServiceFlag::CpsService:
        broadcastTask = pscTask;

        return setupPscServices(server);

    case BleServiceFlag::FtmsService:
        broadcastTask = ftmsTask;

        return setupFtmsServices(server);
    }

    std::unreachable();
}

void BaseMetricsBleService::broadcastBaseMetrics(const BleMetricsModel::BleMetricsData &data)
{
    ASSERT_SETUP_CALLED(parameters.characteristic);

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    if (statusCharacteristic != nullptr && statusCharacteristic->getValue()[0] == FTMSSensorBleFlags::ftmsStatusStopped && data.distance > 0.0)
    {
        statusCharacteristic->setValue(FTMSSensorBleFlags::ftmsStatusStarted);
        statusCharacteristic->notify();
    }

    parameters.data = data;

    const auto coreStackSize = 2'528U;

    const auto result = xTaskCreatePinnedToCore(
        BaseMetricsBleService::broadcastTask,
        "notifyClients",
        coreStackSize,
        &parameters,
        1,
        nullptr,
        0);

    if (result != pdPASS)
    {
        Log.warningln("Failed to start base metrics broadcast task");
    }
}

const std::vector<unsigned short> &BaseMetricsBleService::getClientIds() const
{
    return connectionManager.getClientIds();
}

void (*BaseMetricsBleService::broadcastTask)(void *);

void BaseMetricsBleService::cscTask(void *parameters)
{
    {
        const auto *const params = static_cast<const BaseMetricsBleService::BaseMetricsParams *>(parameters);
        // No copy needed, the shared parameters are only read before the first BLE call

        const auto revTime = toBleEventTime(params->data.revTime, cscWheelTicksPerSecond);
        const auto revCount = static_cast<unsigned int>(std::lround(params->data.distance));
        const auto strokeTime = toBleEventTime(params->data.strokeTime, crankTicksPerSecond);

        const auto length = 11U;
        std::array<unsigned char, length> temp = {
            CSCSensorBleFlags::cscMeasurementFeaturesFlag,

            static_cast<unsigned char>(revCount),
            static_cast<unsigned char>(revCount >> 8),
            static_cast<unsigned char>(revCount >> 16),
            static_cast<unsigned char>(revCount >> 24),

            static_cast<unsigned char>(revTime),
            static_cast<unsigned char>(revTime >> 8),

            static_cast<unsigned char>(params->data.strokeCount),
            static_cast<unsigned char>(params->data.strokeCount >> 8),
            static_cast<unsigned char>(strokeTime),
            static_cast<unsigned char>(strokeTime >> 8),
        };
        params->characteristic->setValue(temp);
        params->characteristic->notify();
    }
    vTaskDelete(nullptr);
}

void BaseMetricsBleService::pscTask(void *parameters)
{
    {
        const auto *const params = static_cast<const BaseMetricsBleService::BaseMetricsParams *>(parameters);
        // No copy needed, the shared parameters are only read before the first BLE call

        const auto revTime = toBleEventTime(params->data.revTime, cpsWheelTicksPerSecond);
        const auto revCount = static_cast<unsigned int>(std::lround(params->data.distance));
        const auto strokeTime = toBleEventTime(params->data.strokeTime, crankTicksPerSecond);
        const auto avgStrokePower = static_cast<short>(std::lround(params->data.avgStrokePower));

        const auto length = 14U;
        std::array<unsigned char, length> temp = {
            static_cast<unsigned char>(PSCSensorBleFlags::pscMeasurementFeaturesFlag),
            static_cast<unsigned char>(PSCSensorBleFlags::pscMeasurementFeaturesFlag >> 8),

            static_cast<unsigned char>(avgStrokePower),
            static_cast<unsigned char>(avgStrokePower >> 8),

            static_cast<unsigned char>(revCount),
            static_cast<unsigned char>(revCount >> 8),
            static_cast<unsigned char>(revCount >> 16),
            static_cast<unsigned char>(revCount >> 24),
            static_cast<unsigned char>(revTime),
            static_cast<unsigned char>(revTime >> 8),

            static_cast<unsigned char>(params->data.strokeCount),
            static_cast<unsigned char>(params->data.strokeCount >> 8),
            static_cast<unsigned char>(strokeTime),
            static_cast<unsigned char>(strokeTime >> 8),
        };

        params->characteristic->setValue(temp);
        params->characteristic->notify();
    }
    vTaskDelete(nullptr);
}

void BaseMetricsBleService::ftmsTask(void *parameters)
{
    {
        const auto *const params = static_cast<const BaseMetricsBleService::BaseMetricsParams *>(parameters);
        // No copy needed, the shared parameters are only read before the first BLE call

        const auto secInMicroSec = 1e6L;
        const auto dragFactor = static_cast<unsigned short>(std::lround(params->data.dragCoefficient * 1e6));

        const auto strokeTimeDelta = ((params->data.strokeTime - params->data.previousStrokeTime) / secInMicroSec / 60U);
        const auto strokeRate = static_cast<unsigned char>(strokeTimeDelta > 0 ? std::lroundl((params->data.strokeCount - params->data.previousStrokeCount) / strokeTimeDelta) : 0);

        const auto revTimeDelta = ((params->data.revTime - params->data.previousRevTime) / secInMicroSec);
        const auto distanceDelta = ((params->data.distance - params->data.previousDistance) / 100U);
        const auto pace500m = static_cast<unsigned short>(distanceDelta > 0 ? std::lroundl(std::min<long double>(500U * (revTimeDelta / distanceDelta), std::numeric_limits<unsigned short>::max())) : 0);
        const auto distance = static_cast<unsigned int>(std::lround(params->data.distance / 100U));
        const auto avgStrokePower = static_cast<short>(std::lround(params->data.avgStrokePower));

        const auto length = 14U;
        std::array<unsigned char, length> temp = {
            static_cast<unsigned char>(FTMSSensorBleFlags::ftmsMeasurementFeaturesFlag),
            static_cast<unsigned char>(FTMSSensorBleFlags::ftmsMeasurementFeaturesFlag >> 8),

            // Stroke rate is with a resolution of 0.5. While this works for a rower it will not work for a kayak erg in all cases (as kayak stroke rate can be up to 160spm)
            static_cast<unsigned char>(std::min<int>(strokeRate * 2, std::numeric_limits<unsigned char>::max())),
            static_cast<unsigned char>(params->data.strokeCount),
            static_cast<unsigned char>(params->data.strokeCount >> 8),

            static_cast<unsigned char>(distance),
            static_cast<unsigned char>(distance >> 8),
            static_cast<unsigned char>(distance >> 16),

            static_cast<unsigned char>(pace500m),
            static_cast<unsigned char>(pace500m >> 8),

            static_cast<unsigned char>(avgStrokePower),
            static_cast<unsigned char>(avgStrokePower >> 8),

            static_cast<unsigned char>(dragFactor),
            static_cast<unsigned char>(dragFactor >> 8),
        };

        params->characteristic->setValue(temp);
        params->characteristic->notify();
    }
    vTaskDelete(nullptr);
}

NimBLEService *BaseMetricsBleService::setupCscServices(NimBLEServer *const server)
{
    Log.infoln("Setting up Cycling Speed and Cadence Profile");

    auto *const cscService = server->createService(CSCSensorBleFlags::cyclingSpeedCadenceSvcUuid);
    parameters.characteristic = cscService->createCharacteristic(CSCSensorBleFlags::cscMeasurementUuid, NIMBLE_PROPERTY::NOTIFY);
    parameters.characteristic->setCallbacks(&connectionManager);

    cscService
        ->createCharacteristic(CSCSensorBleFlags::cscFeatureUuid, NIMBLE_PROPERTY::READ)
        ->setValue(CSCSensorBleFlags::cscFeaturesFlag);

    cscService
        ->createCharacteristic(CommonBleFlags::sensorLocationUuid, NIMBLE_PROPERTY::READ)
        ->setValue(CommonBleFlags::sensorLocationFlag);

    cscService->createCharacteristic(CSCSensorBleFlags::cscControlPointUuid, NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::INDICATE)->setCallbacks(&controlPointCallbacks);

    return cscService;
}

NimBLEService *BaseMetricsBleService::setupPscServices(NimBLEServer *const server)
{
    Log.infoln("Setting up Cycling Power Profile");
    auto *const pscService = server->createService(PSCSensorBleFlags::cyclingPowerSvcUuid);
    parameters.characteristic = pscService->createCharacteristic(PSCSensorBleFlags::pscMeasurementUuid, NIMBLE_PROPERTY::NOTIFY);
    parameters.characteristic->setCallbacks(&connectionManager);

    pscService
        ->createCharacteristic(PSCSensorBleFlags::pscFeatureUuid, NIMBLE_PROPERTY::READ)
        ->setValue(PSCSensorBleFlags::pscFeaturesFlag);

    pscService
        ->createCharacteristic(CommonBleFlags::sensorLocationUuid, NIMBLE_PROPERTY::READ)
        ->setValue(CommonBleFlags::sensorLocationFlag);

    pscService->createCharacteristic(PSCSensorBleFlags::pscControlPointUuid, NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::INDICATE)->setCallbacks(&controlPointCallbacks);

    return pscService;
}

NimBLEService *BaseMetricsBleService::setupFtmsServices(NimBLEServer *const server)
{
    Log.infoln("Setting up Fitness Machine Profile");

    auto *const ftmsService = server->createService(FTMSSensorBleFlags::ftmsSvcUuid);
    parameters.characteristic = ftmsService->createCharacteristic(FTMSSensorBleFlags::rowerDataUuid, NIMBLE_PROPERTY::NOTIFY);
    parameters.characteristic->setCallbacks(&connectionManager);

    ftmsService->createCharacteristic(FTMSSensorBleFlags::ftmsControlPointUuid, NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::INDICATE)->setCallbacks(&controlPointCallbacks);

    statusCharacteristic = ftmsService->createCharacteristic(FTMSSensorBleFlags::ftmsStatusUuid, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
    statusCharacteristic->setValue(FTMSSensorBleFlags::ftmsStatusStopped);
    const std::array<unsigned char, 8U> featuresValue = {
        static_cast<unsigned char>(FTMSSensorBleFlags::ftmsFeaturesFlag),
        static_cast<unsigned char>(FTMSSensorBleFlags::ftmsFeaturesFlag >> 8U),
        static_cast<unsigned char>(FTMSSensorBleFlags::ftmsFeaturesFlag >> 16U),
        static_cast<unsigned char>(FTMSSensorBleFlags::ftmsFeaturesFlag >> 24U),
    };
    ftmsService
        ->createCharacteristic(FTMSSensorBleFlags::ftmsFeaturesUuid, NIMBLE_PROPERTY::READ)
        ->setValue(featuresValue);

    return ftmsService;
}
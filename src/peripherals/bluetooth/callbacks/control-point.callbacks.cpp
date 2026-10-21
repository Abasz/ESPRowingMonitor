#include <array>
#include <cstring>
#include <iterator>
#include <limits>
#include <ranges>
#include <string>
#include <utility>

#include "ArduinoLog.h"
#include "NimBLEDevice.h"

#include "globals.h"

#include "./control-point.callbacks.h"

#include "../../../utils/EEPROM/EEPROM.service.interface.h"
#include "../../../utils/configuration.h"
#include "../../../utils/enums.h"
#include "../../../utils/settings.model.h"
#include "../ble-services/settings.service.interface.h"
#include "../ble.enums.h"

namespace
{
    constexpr unsigned long restartDelayMs = 100UL;

    [[nodiscard]] constexpr std::array<unsigned char, 3U> makeResponse(
        const ControlPointResponseCodes responseCode,
        const SettingsOpCodes echoedOpCode,
        const ResponseOpCodes result) noexcept
    {
        return {
            std::to_underlying(responseCode),
            std::to_underlying(echoedOpCode),
            std::to_underlying(result),
        };
    }

    [[nodiscard]] constexpr ControlPointResponseCodes standardResponseCode(const BleServiceFlag serviceFlag) noexcept
    {
        switch (serviceFlag)
        {
        case BleServiceFlag::CpsService:
            return ControlPointResponseCodes::Cps;
        case BleServiceFlag::CscService:
            return ControlPointResponseCodes::Csc;
        case BleServiceFlag::FtmsService:
            return ControlPointResponseCodes::Ftms;
        }
        std::unreachable();
    }
}

ControlPointCallbacks::ControlPointCallbacks(ISettingsBleService &_settingsBleService, IEEPROMService &_eepromService) : settingsBleService(_settingsBleService), eepromService(_eepromService)
{
}

void ControlPointCallbacks::onWrite(NimBLECharacteristic *const pCharacteristic, [[maybe_unused]] NimBLEConnInfo &connInfo)
{
    NimBLEAttValue message = pCharacteristic->getValue();

    Log.verboseln("Incoming connection");

    const auto serviceFlag = eepromService.getBleServiceFlag();
    const auto responseCode = standardResponseCode(serviceFlag);

    if (message.size() == 0)
    {
        Log.infoln("Invalid request, no Op Code");
        pCharacteristic->setValue(makeResponse(responseCode, SettingsOpCodes{0U}, ResponseOpCodes::OperationFailed));
        pCharacteristic->indicate();

        return;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto opCode = SettingsOpCodes{message[0]};

    Log.infoln("Op Code: %d; Length: %d", std::to_underlying(opCode), message.size());

    const auto isFtms = serviceFlag == BleServiceFlag::FtmsService;

    switch (opCode)
    {

    // The case values below are CPS (Cycling Power Service) op code names reused as numeric identifiers for FTMS.
    case SettingsOpCodes::RequestControlFtms:
    case SettingsOpCodes::SetCumulativeValue: // FTMS Reset
    case SettingsOpCodes::RequestChainLength: // FTMS Start or Resume
    case SettingsOpCodes::SetChainWeight:     // FTMS Stop or Pause
    {
        Log.infoln("%s Op Code: %d", isFtms ? "Control Not Permitted" : "Not Supported", std::to_underlying(opCode));

        pCharacteristic->setValue(makeResponse(responseCode, opCode, isFtms ? ResponseOpCodes::ControlNotPermitted : ResponseOpCodes::UnsupportedOpCode));
    }
    break;

    case SettingsOpCodes::SetLogLevel:
    {
        Log.infoln("Set LogLevel");
        pCharacteristic->setValue(makeResponse(responseCode, opCode, processLogLevel(message)));
    }
    break;

    case SettingsOpCodes::ChangeBleService:
    {
        Log.infoln("Change BLE Service");
        pCharacteristic->setValue(makeResponse(responseCode, opCode, processBleServiceChange(message)));
    }
    break;

    case SettingsOpCodes::SetSdCardLogging:
    {
        Log.infoln("Change Sd Card Logging");
        pCharacteristic->setValue(makeResponse(responseCode, opCode, processSdCardLogging(message)));
    }
    break;

    case SettingsOpCodes::SetDeltaTimeLogging:
    {
        Log.infoln("Change deltaTime logging");
        pCharacteristic->setValue(makeResponse(responseCode, opCode, processDeltaTimeLogging(message)));
    }
    break;

    case SettingsOpCodes::SetMachineSettings:
    {
        Log.infoln("Change Machine Settings");
        pCharacteristic->setValue(makeResponse(responseCode, opCode, processMachineSettingsChange(message)));
    }
    break;

    case SettingsOpCodes::SetSensorSignalSettings:
    {
        Log.infoln("Change Sensor Signal Filter Settings");
        pCharacteristic->setValue(makeResponse(responseCode, opCode, processSensorSignalSettingsChange(message)));
    }
    break;

    case SettingsOpCodes::SetDragFactorSettings:
    {
        Log.infoln("Change Drag Factor Settings");
        pCharacteristic->setValue(makeResponse(responseCode, opCode, processDragFactorSettingsChange(message)));
    }
    break;

    case SettingsOpCodes::SetStrokeDetectionSettings:
    {
        Log.infoln("Change Stroke Detection Settings");
        pCharacteristic->setValue(makeResponse(responseCode, opCode, processStrokeDetectionSettingsChange(message)));
    }
    break;

    case SettingsOpCodes::RestartDevice:
    {
        Log.verboseln("Restarting device...");
        pCharacteristic->setValue(makeResponse(responseCode, opCode, ResponseOpCodes::Successful));
        restartWithDelay(restartDelayMs);
    }
    break;

    default:
    {
        Log.infoln("Not Supported Op Code: %d", std::to_underlying(opCode));
        pCharacteristic->setValue(makeResponse(responseCode, opCode, ResponseOpCodes::UnsupportedOpCode));
    }
    break;
    }

    Log.verboseln("Send indicate");
    pCharacteristic->indicate();
}

ResponseOpCodes ControlPointCallbacks::processLogLevel(const NimBLEAttValue &message)
{
    if (message.size() != 2)
    {
        return ResponseOpCodes::InvalidParameter;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto logLevel = message[1];
    if (!isInBounds(logLevel, std::to_underlying(ArduinoLogLevel::LogLevelSilent), std::to_underlying(ArduinoLogLevel::LogLevelVerbose)))
    {
        return ResponseOpCodes::InvalidParameter;
    }

    Log.infoln("New LogLevel: %d", logLevel);
    eepromService.setLogLevel(ArduinoLogLevel{logLevel});

    settingsBleService.broadcastSettings();

    return ResponseOpCodes::Successful;
}

ResponseOpCodes ControlPointCallbacks::processSdCardLogging(const NimBLEAttValue &message)
{
    if (message.size() != 2)
    {
        Log.infoln("Invalid OP command for setting SD Card logging, missing parameter (size: %d)", message.size());

        return ResponseOpCodes::InvalidParameter;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto value = static_cast<unsigned int>(message[1]);
    if (!isInBounds(value, 0U, 1U))
    {
        Log.infoln("Invalid OP command for setting SD Card logging, this should be a bool: %d", value);

        return ResponseOpCodes::InvalidParameter;
    }

    const auto shouldEnable = static_cast<bool>(value);
    Log.infoln("%s SdCard logging", shouldEnable ? "Enable" : "Disable");
    eepromService.setLogToSdCard(shouldEnable);

    settingsBleService.broadcastSettings();

    return ResponseOpCodes::Successful;
}

ResponseOpCodes ControlPointCallbacks::processDeltaTimeLogging(const NimBLEAttValue &message)
{
    if (message.size() != 2)
    {
        Log.infoln("Invalid OP command for setting deltaTime logging, missing parameter (size: %d)", message.size());

        return ResponseOpCodes::InvalidParameter;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto value = static_cast<unsigned int>(message[1]);
    if (!isInBounds(value, 0U, 1U))
    {
        Log.infoln("Invalid OP command for setting deltaTime logging, this should be a bool: %d", value);

        return ResponseOpCodes::InvalidParameter;
    }

    const auto shouldEnable = static_cast<bool>(value);

    Log.infoln("%s deltaTime logging", shouldEnable ? "Enable" : "Disable");
    eepromService.setLogToBluetooth(shouldEnable);

    settingsBleService.broadcastSettings();

    return ResponseOpCodes::Successful;
}

ResponseOpCodes ControlPointCallbacks::processBleServiceChange(const NimBLEAttValue &message)
{
    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    if (message.size() != 2 || !isInBounds(message[1], std::to_underlying(BleServiceFlag::CpsService), std::to_underlying(BleServiceFlag::FtmsService)))
    {
        return ResponseOpCodes::InvalidParameter;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto newServiceFlag = BleServiceFlag{message[1]};

    std::string flagString;
    switch (newServiceFlag)
    {
    case BleServiceFlag::CpsService:
        flagString = "CPS";
        break;

    case BleServiceFlag::CscService:
        flagString = "CSC";
        break;

    case BleServiceFlag::FtmsService:
        flagString = "FTMS";
        break;
    }

    Log.infoln("New BLE Service: %s", flagString.c_str());
    eepromService.setBleServiceFlag(newServiceFlag);

    settingsBleService.broadcastSettings();

    Log.verboseln("Restarting device...");
    restartWithDelay(restartDelayMs);

    return ResponseOpCodes::Successful;
}

ResponseOpCodes ControlPointCallbacks::processMachineSettingsChange(const NimBLEAttValue &message)
{
    if constexpr (!Configurations::isRuntimeSettingsEnabled)
    {
        return ResponseOpCodes::UnsupportedOpCode;
    }

    const auto opCodePayloadSize = 1U;
    if (message.size() != opCodePayloadSize + ISettingsBleService::machineSettingsPayloadSize)
    {
        Log.infoln("Malformed OP command for changing machine settings");

        return ResponseOpCodes::InvalidParameter;
    }
    auto bytePosition = opCodePayloadSize;

    float flywheelInertia = 0.0F;
    std::memcpy(&flywheelInertia, std::ranges::next(message.data(), bytePosition), ISettingsBleService::flywheelInertiaPayloadSize);
    bytePosition += ISettingsBleService::flywheelInertiaPayloadSize;

    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const float magicNumber = static_cast<float>(message[bytePosition]) / ISettingsBleService::magicNumberScale;
    bytePosition += ISettingsBleService::magicNumberPayloadSize;

    unsigned char impulsesPerRevolution = message[bytePosition];
    bytePosition += ISettingsBleService::impulsesPerRevolutionPayloadSize;

    const auto mToCm = 100.0F;
    const float sprocketRadius = static_cast<float>(message[bytePosition] | message[bytePosition + 1] << 8) /
                                 ISettingsBleService::sprocketRadiusScale / mToCm;
    // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

    const RowerProfile::MachineSettings newMachineSettings{
        .impulsesPerRevolution = impulsesPerRevolution,
        .flywheelInertia = flywheelInertia,
        .concept2MagicNumber = magicNumber,
        .sprocketRadius = sprocketRadius,
    };

    if (!eepromService.validateMachineSettings(newMachineSettings))
    {
        return ResponseOpCodes::OperationFailed;
    }

    eepromService.setMachineSettings(newMachineSettings);

    settingsBleService.broadcastSettings();

    return ResponseOpCodes::Successful;
}

ResponseOpCodes ControlPointCallbacks::processSensorSignalSettingsChange(const NimBLEAttValue &message)
{
    if constexpr (!Configurations::isRuntimeSettingsEnabled)
    {
        return ResponseOpCodes::UnsupportedOpCode;
    }

    const auto opCodePayloadSize = 1U;
    if (message.size() != opCodePayloadSize + ISettingsBleService::sensorSignalSettingsPayloadSize)
    {
        Log.infoln("Malformed OP command for sensor signal settings");

        return ResponseOpCodes::InvalidParameter;
    }
    auto bytePosition = opCodePayloadSize;

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto scaledRotationDebounce = static_cast<unsigned int>(message[bytePosition]) * ISettingsBleService::debounceTimeScale;
    if (!isInBounds(scaledRotationDebounce, 1U, static_cast<unsigned int>(std::numeric_limits<unsigned short>::max())))
    {
        Log.infoln("Invalid rotation debounce time, should be between 1ms and %dms", std::numeric_limits<unsigned short>::max() / ISettingsBleService::debounceTimeScale);

        return ResponseOpCodes::InvalidParameter;
    }
    const auto rotationDebounce = static_cast<unsigned short>(scaledRotationDebounce);
    bytePosition += ISettingsBleService::rotationDebouncePayloadSize;

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto rowingStoppedThresholdPeriod = message[bytePosition] * static_cast<unsigned int>(ISettingsBleService::rowingStoppedThresholdScale);

    const RowerProfile::SensorSignalSettings newSensorSignalSettings{
        .rotationDebounceTimeMin = rotationDebounce,
        .rowingStoppedThresholdPeriod = rowingStoppedThresholdPeriod,
    };

    if (!eepromService.validateSensorSignalSettings(newSensorSignalSettings))
    {
        return ResponseOpCodes::OperationFailed;
    }

    eepromService.setSensorSignalSettings(newSensorSignalSettings);

    settingsBleService.broadcastSettings();

    return ResponseOpCodes::Successful;
}

ResponseOpCodes ControlPointCallbacks::processDragFactorSettingsChange(const NimBLEAttValue &message)
{
    if constexpr (!Configurations::isRuntimeSettingsEnabled)
    {
        return ResponseOpCodes::UnsupportedOpCode;
    }

    const auto opCodePayloadSize = 1U;
    if (message.size() != opCodePayloadSize + ISettingsBleService::dragFactorSettingsPayloadSize)
    {
        Log.infoln("Malformed OP command for drag factor settings");

        return ResponseOpCodes::InvalidParameter;
    }
    auto bytePosition = opCodePayloadSize;

    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto goodnessOfFitThreshold = static_cast<float>(message[bytePosition]) / ISettingsBleService::goodnessOfFitThresholdScale;
    bytePosition += ISettingsBleService::goodnessOfFitPayloadSize;

    const auto dragFactorRecoveryPeriod = message[bytePosition] * static_cast<unsigned int>(ISettingsBleService::dragFactorRecoveryPeriodScale);
    bytePosition += ISettingsBleService::dragFactorRecoveryPeriodPayloadSize;

    const float lowerDragFactorThreshold = static_cast<float>(message[bytePosition] | message[bytePosition + 1] << 8) / ISettingsBleService::dragFactorThresholdScale;
    bytePosition += ISettingsBleService::lowerDragFactorPayloadSize;

    const float upperDragFactorThreshold = static_cast<float>(message[bytePosition] | message[bytePosition + 1] << 8) / ISettingsBleService::dragFactorThresholdScale;
    bytePosition += ISettingsBleService::upperDragFactorPayloadSize;

    const unsigned char dragCoefficientsArrayLength = message[bytePosition];
    // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

    const RowerProfile::DragFactorSettings newDragFactorSettings{
        .goodnessOfFitThreshold = goodnessOfFitThreshold,
        .maxDragFactorRecoveryPeriod = dragFactorRecoveryPeriod,
        .lowerDragFactorThreshold = lowerDragFactorThreshold,
        .upperDragFactorThreshold = upperDragFactorThreshold,
        .dragCoefficientsArrayLength = dragCoefficientsArrayLength,
    };

    if (!eepromService.validateDragFactorSettings(newDragFactorSettings))
    {
        return ResponseOpCodes::OperationFailed;
    }

    eepromService.setDragFactorSettings(newDragFactorSettings);

    settingsBleService.broadcastSettings();

    return ResponseOpCodes::Successful;
}

ResponseOpCodes ControlPointCallbacks::processStrokeDetectionSettingsChange(const NimBLEAttValue &message)
{
    if constexpr (!Configurations::isRuntimeSettingsEnabled)
    {
        return ResponseOpCodes::UnsupportedOpCode;
    }

    const auto opCodePayloadSize = 1U;
    if (message.size() != opCodePayloadSize + ISettingsBleService::strokeSettingsPayloadSize)
    {
        Log.infoln("Malformed OP command for stroke detection settings");

        return ResponseOpCodes::InvalidParameter;
    }
    auto bytePosition = opCodePayloadSize;

    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const unsigned char impulseAndDetection = message[bytePosition];
    const auto strokeDetectionType = StrokeDetectionType{static_cast<unsigned char>(impulseAndDetection & 0x03)};
    const unsigned char impulseDataArrayLength = (impulseAndDetection >> 2U) & 0x1F;
    bytePosition += ISettingsBleService::impulseAndDetectionTypePayloadSize;

    const float minimumPoweredTorque = static_cast<float>(static_cast<short>(message[bytePosition] | message[bytePosition + 1] << 8)) / ISettingsBleService::poweredTorqueScale;
    bytePosition += ISettingsBleService::poweredTorquePayloadSize;

    const float minimumDragTorque = static_cast<float>(static_cast<short>(message[bytePosition] | message[bytePosition + 1] << 8)) / ISettingsBleService::dragTorqueScale;
    bytePosition += ISettingsBleService::dragTorquePayloadSize;

    const float minimumRecoverySlope = static_cast<float>(static_cast<short>(message[bytePosition] | message[bytePosition + 1] << 8)) / ISettingsBleService::recoverySlopeScale;
    bytePosition += ISettingsBleService::recoverySlopePayloadSize;

    const auto strokeTimes = static_cast<unsigned int>(message[bytePosition] | message[bytePosition + 1] << 8 | message[bytePosition + 2] << 16);
    const auto minimumRecoveryTime = (strokeTimes & 0xFFF) * ISettingsBleService::minimumStrokeTimesScale;
    const auto minimumDriveTime = (strokeTimes >> 12) * ISettingsBleService::minimumStrokeTimesScale;
    bytePosition += ISettingsBleService::minimumStrokeTimesPayloadSize;

    const auto driveHandleForcesMaxCapacity = message[bytePosition];
    // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

    const RowerProfile::StrokePhaseDetectionSettings newStrokeDetectionSettings{
        .strokeDetectionType = strokeDetectionType,
        .minimumPoweredTorque = minimumPoweredTorque,
        .minimumDragTorque = minimumDragTorque,
        .minimumRecoverySlope = minimumRecoverySlope,
        .minimumRecoveryTime = minimumRecoveryTime,
        .minimumDriveTime = minimumDriveTime,
        .impulseDataArrayLength = impulseDataArrayLength,
        .driveHandleForcesMaxCapacity = driveHandleForcesMaxCapacity,
    };

    if (!eepromService.validateStrokePhaseDetectionSettings(newStrokeDetectionSettings))
    {
        return ResponseOpCodes::OperationFailed;
    }

    eepromService.setStrokePhaseDetectionSettings(newStrokeDetectionSettings);

    settingsBleService.broadcastStrokeDetectionSettings();

    return ResponseOpCodes::Successful;
}
#include <cstdio>
#include <limits>
#include <string>
#include <type_traits>
#include <utility>

#include "soc/gpio_num.h"

#include "ArduinoLog.h"
#include "Preferences.h"

#include "globals.h"

#include "./EEPROM.service.h"

#include "../configuration.h"
#include "../enums.h"
#include "../macros.h"
#include "../settings.model.h"

EEPROMService::EEPROMService(Preferences &_preferences) : preferences(_preferences)
{
}

// TODO: determine if the preferences.end() function call is necessary in my case
void EEPROMService::setup()
{
    Log.infoln("Setup EEPROM Data store");
    if (!preferences.begin("monitorSettings"))
    {
        Log.warningln("Error opening EEPROM using default ESP Rowing Monitor settings");
    }

    initializeBaseSettings();

    if constexpr (Configurations::isRuntimeSettingsEnabled)
    {
        initializeMachineSettings();
        initializeSensorSignalSettings();
        initializeDragFactorSettings();
        initializeStrokePhaseDetectionSettings();
    }

    Log.verboseln("Free NVS entries: %u", preferences.freeEntries());
}

void EEPROMService::setLogLevel(const ArduinoLogLevel newLogLevel)
{
    if (!isInBounds(newLogLevel, ArduinoLogLevel::LogLevelSilent, ArduinoLogLevel::LogLevelVerbose))
    {
        Log.errorln("Invalid LogLevel setting, should be between %d and %d", std::to_underlying(ArduinoLogLevel::LogLevelSilent), std::to_underlying(ArduinoLogLevel::LogLevelVerbose));

        return;
    }

    preferences.putUChar(logLevelAddress, std::to_underlying(newLogLevel));
    Log.setLevel(newLogLevel);
    logLevel = newLogLevel;
}

void EEPROMService::setLogToBluetooth(const bool shouldLogToBluetooth)
{
    if constexpr (!Configurations::enableBluetoothDeltaTimeLogging)
    {
        Log.warningln("Not able to change Bluetooth deltaTime logging as the feature is disabled");

        return;
    }
    preferences.putBool(bluetoothDeltaTimeLoggingAddress, shouldLogToBluetooth);
    logToBluetooth = shouldLogToBluetooth;
}

void EEPROMService::setLogToSdCard(const bool shouldLogToSdCard)
{
    if constexpr (!Configurations::supportSdCardLogging)
    {
        Log.warningln("Not able to change Sd card logging as the feature is disabled");

        return;
    }

    if constexpr (Configurations::sdCardChipSelectPin == GPIO_NUM_NC)
    {
        Log.warningln("Not able to change Sd card logging as the chip select pin is not provided");

        return;
    }

    preferences.putBool(sdCardLoggingAddress, shouldLogToSdCard);
    logToSdCard = shouldLogToSdCard;
}

void EEPROMService::setBleServiceFlag(const BleServiceFlag newServiceFlag)
{
    if (!isInBounds(newServiceFlag, BleServiceFlag::CpsService, BleServiceFlag::FtmsService))
    {
        Log.errorln("Invalid BLE Service setting, should be between %d and %d", std::to_underlying(BleServiceFlag::CpsService), std::to_underlying(BleServiceFlag::FtmsService));

        return;
    }

    preferences.putUChar(bleServiceFlagAddress, std::to_underlying(newServiceFlag));
}

void EEPROMService::setMachineSettings(const RowerProfile::MachineSettings newMachineSettings)
{
    if constexpr (!Configurations::isRuntimeSettingsEnabled)
    {
        Log.warningln("Not able to set machine settings as runtime settings is not enabled");

        return;
    }

    if (!validateMachineSettings(newMachineSettings))
    {
        return;
    }

    preferences.putUChar(impulsesPerRevolutionAddress, newMachineSettings.impulsesPerRevolution);
    preferences.putFloat(sprocketRadiusAddress, newMachineSettings.sprocketRadius);
    preferences.putFloat(flywheelInertiaAddress, newMachineSettings.flywheelInertia);
    preferences.putFloat(concept2MagicNumberAddress, newMachineSettings.concept2MagicNumber);
}

void EEPROMService::setSensorSignalSettings(const RowerProfile::SensorSignalSettings newSensorSignalSettings)
{
    if constexpr (!Configurations::isRuntimeSettingsEnabled)
    {
        Log.warningln("Not able to set signal settings as runtime settings is not enabled");

        return;
    }

    if (!validateSensorSignalSettings(newSensorSignalSettings))
    {
        return;
    }

    preferences.putUShort(rotationDebounceAddress, newSensorSignalSettings.rotationDebounceTimeMin);
    preferences.putUInt(rowingStoppedPeriodAddress, newSensorSignalSettings.rowingStoppedThresholdPeriod);
}

void EEPROMService::setDragFactorSettings(const RowerProfile::DragFactorSettings newDragFactorSettings)
{
    if constexpr (!Configurations::isRuntimeSettingsEnabled)
    {
        Log.warningln("Not able to set drag factor settings as runtime settings is not enabled");

        return;
    }

    if (!validateDragFactorSettings(newDragFactorSettings))
    {
        return;
    }

    preferences.putFloat(goodnessOfFitAddress, newDragFactorSettings.goodnessOfFitThreshold);
    preferences.putUInt(maxDragFactorRecoveryPeriodAddress, newDragFactorSettings.maxDragFactorRecoveryPeriod);
    preferences.putFloat(lowerDragFactorThresholdAddress, newDragFactorSettings.lowerDragFactorThreshold);
    preferences.putFloat(upperDragFactorThresholdAddress, newDragFactorSettings.upperDragFactorThreshold);
    preferences.putUChar(dragCoefficientsArrayLengthAddress, newDragFactorSettings.dragCoefficientsArrayLength);
}

void EEPROMService::setStrokePhaseDetectionSettings(const RowerProfile::StrokePhaseDetectionSettings newStrokePhaseDetectionSettings)
{
    if constexpr (!Configurations::isRuntimeSettingsEnabled)
    {
        Log.warningln("Not able to set stroke phase detection settings as runtime settings is not enabled");

        return;
    }

    if (!validateStrokePhaseDetectionSettings(newStrokePhaseDetectionSettings))
    {
        return;
    }

    preferences.putUChar(strokeDetectionTypeAddress, std::to_underlying(newStrokePhaseDetectionSettings.strokeDetectionType));
    preferences.putFloat(minimumPoweredTorqueAddress, newStrokePhaseDetectionSettings.minimumPoweredTorque);
    preferences.putFloat(minimumDragTorqueAddress, newStrokePhaseDetectionSettings.minimumDragTorque);
    preferences.putFloat(minimumRecoverySlopeAddress, newStrokePhaseDetectionSettings.minimumRecoverySlope);
    preferences.putUInt(minimumRecoveryTimeAddress, newStrokePhaseDetectionSettings.minimumRecoveryTime);
    preferences.putUInt(minimumDriveTimeAddress, newStrokePhaseDetectionSettings.minimumDriveTime);
    preferences.putUChar(impulseDataArrayLengthAddress, newStrokePhaseDetectionSettings.impulseDataArrayLength);
    preferences.putUChar(driveHandleForcesMaxCapacityAddress, newStrokePhaseDetectionSettings.driveHandleForcesMaxCapacity);
}

BleServiceFlag EEPROMService::getBleServiceFlag() const
{
    return bleServiceFlag;
}

ArduinoLogLevel EEPROMService::getLogLevel() const
{
    return logLevel;
}

bool EEPROMService::getLogToBluetooth() const
{
    return logToBluetooth;
}

bool EEPROMService::getLogToSdCard() const
{
    return logToSdCard;
}

RowerProfile::MachineSettings EEPROMService::getMachineSettings() const
{
    return RowerProfile::MachineSettings{
        .impulsesPerRevolution = impulsesPerRevolution,
        .flywheelInertia = flywheelInertia,
        .concept2MagicNumber = concept2MagicNumber,
        .sprocketRadius = sprocketRadius,
    };
}

RowerProfile::SensorSignalSettings EEPROMService::getSensorSignalSettings() const
{
    return RowerProfile::SensorSignalSettings{
        .rotationDebounceTimeMin = rotationDebounceTimeMin,
        .rowingStoppedThresholdPeriod = rowingStoppedThresholdPeriod,
    };
}

RowerProfile::DragFactorSettings EEPROMService::getDragFactorSettings() const
{
    return RowerProfile::DragFactorSettings{
        .goodnessOfFitThreshold = goodnessOfFitThreshold,
        .maxDragFactorRecoveryPeriod = maxDragFactorRecoveryPeriod,
        .lowerDragFactorThreshold = lowerDragFactorThreshold,
        .upperDragFactorThreshold = upperDragFactorThreshold,
        .dragCoefficientsArrayLength = dragCoefficientsArrayLength,
    };
}

RowerProfile::StrokePhaseDetectionSettings EEPROMService::getStrokePhaseDetectionSettings() const
{
    return RowerProfile::StrokePhaseDetectionSettings{
        .strokeDetectionType = strokeDetectionType,
        .minimumPoweredTorque = minimumPoweredTorque,
        .minimumDragTorque = minimumDragTorque,
        .minimumRecoverySlope = minimumRecoverySlope,
        .minimumRecoveryTime = minimumRecoveryTime,
        .minimumDriveTime = minimumDriveTime,
        .impulseDataArrayLength = impulseDataArrayLength,
        .driveHandleForcesMaxCapacity = driveHandleForcesMaxCapacity,
    };
}

bool EEPROMService::validateMachineSettings(const RowerProfile::MachineSettings &newMachineSettings) const
{
    if (!isInBounds(newMachineSettings.concept2MagicNumber, 0.0F, std::numeric_limits<float>::max()))
    {
        Log.errorln("Invalid magic number, should be greater than 0");

        return false;
    }

    if (!isInBounds(newMachineSettings.flywheelInertia, 0.0F, std::numeric_limits<float>::max()))
    {
        Log.errorln("Invalid flywheel inertia, should be greater than 0");

        return false;
    }

    if (!isInBounds(newMachineSettings.sprocketRadius, 0.0F, std::numeric_limits<float>::max()))
    {
        Log.errorln("Invalid sprocket radius, should be greater than 0");

        return false;
    }

    constexpr unsigned char maxImpulsesPerRevolution = MAX_IMPULSES_PER_REVOLUTION;
    if (!isInBounds(newMachineSettings.impulsesPerRevolution, static_cast<unsigned char>(1U), maxImpulsesPerRevolution))
    {
        Log.errorln("Invalid impulses per revolution, should be between 1 and %d", maxImpulsesPerRevolution);

        return false;
    }

    return true;
}

bool EEPROMService::validateSensorSignalSettings(const RowerProfile::SensorSignalSettings &newSensorSignalSettings) const
{
    const auto minRowingStoppedThresholdPeriod = 4'000'000U;
    if (!isInBounds(newSensorSignalSettings.rowingStoppedThresholdPeriod, minRowingStoppedThresholdPeriod, std::numeric_limits<unsigned int>::max()))
    {
        Log.errorln("Invalid rowing stopped threshold period, should be greater than 4 seconds");

        return false;
    }

    if (!isInBounds(newSensorSignalSettings.rotationDebounceTimeMin, static_cast<unsigned short>(1U), std::numeric_limits<unsigned short>::max()))
    {
        Log.errorln("Invalid rotation debounce time, should be between 1us and %ums", std::numeric_limits<unsigned short>::max() / 1'000U);

        return false;
    }

    const unsigned int currentMaxDragFactorRecovery = preferences.getUInt(maxDragFactorRecoveryPeriodAddress, maxDragFactorRecoveryPeriod);

    const auto maxDragFactorRecoveryDatapointCount = 1'000U;
    const auto possibleRecoveryDatapointCount = currentMaxDragFactorRecovery / newSensorSignalSettings.rotationDebounceTimeMin;
    if (!isInBounds(possibleRecoveryDatapointCount, 0U, maxDragFactorRecoveryDatapointCount))
    {
        Log.errorln("Invalid rotation debounce time, theoretically the recovery may end up creating a vector with a max of %d data points (which amount in reality would depend on, among others, the drag) that would use up too much memory and crash the application. Based on the current settings it should be between %dus and %dus", possibleRecoveryDatapointCount, currentMaxDragFactorRecovery / maxDragFactorRecoveryDatapointCount, std::numeric_limits<unsigned short>::max());

        return false;
    }

    return true;
}

bool EEPROMService::validateDragFactorSettings(const RowerProfile::DragFactorSettings &newDragFactorSettings) const
{
    if (!isInBounds(newDragFactorSettings.goodnessOfFitThreshold, 0.0F, 1.0F))
    {
        Log.errorln("Invalid goodness of fit threshold, should be between 0 and 1");

        return false;
    }

    const unsigned short currentRotationDebounceTimeMin = preferences.getUShort(rotationDebounceAddress, rotationDebounceTimeMin);

    const auto maxDragFactorRecoveryDatapointCount = 1'000U;
    const auto possibleRecoveryDatapointCount = newDragFactorSettings.maxDragFactorRecoveryPeriod / currentRotationDebounceTimeMin;
    if (!isInBounds(possibleRecoveryDatapointCount, 0U, maxDragFactorRecoveryDatapointCount))
    {
        Log.errorln("Invalid max drag factor recovery period, theoretically the recovery may end up creating a vector with a max of %d data points (which amount in reality would depend on, among others, the drag) that would use up too much memory and crash the application. Based on the current settings it should be between 0 and %dus", possibleRecoveryDatapointCount, maxDragFactorRecoveryDatapointCount * currentRotationDebounceTimeMin);

        return false;
    }

    if (!isInBounds(newDragFactorSettings.lowerDragFactorThreshold, 0.0F, std::numeric_limits<float>::max()))
    {
        Log.errorln("Invalid lower drag factor threshold, should be greater than 0");

        return false;
    }

    if (!isInBounds(newDragFactorSettings.upperDragFactorThreshold, 0.0F, std::numeric_limits<float>::max()))
    {
        Log.errorln("Invalid upper drag factor threshold, should be greater than 0");

        return false;
    }

    if (!isInBounds(newDragFactorSettings.dragCoefficientsArrayLength, static_cast<unsigned char>(1U), std::numeric_limits<unsigned char>::max()))
    {
        Log.errorln("Invalid drag coefficients array length, should be at least 1");

        return false;
    }

    return true;
}

bool EEPROMService::validateStrokePhaseDetectionSettings(const RowerProfile::StrokePhaseDetectionSettings &newStrokePhaseDetectionSettings) const
{
    if (!isInBounds(newStrokePhaseDetectionSettings.strokeDetectionType, StrokeDetectionType::Torque, StrokeDetectionType::Both))
    {
        Log.errorln("Invalid stroke detection type, should be between %d and %d", std::to_underlying(StrokeDetectionType::Torque), std::to_underlying(StrokeDetectionType::Both));

        return false;
    }

    constexpr unsigned char maxImpulseLength = std::is_same_v<Configurations::precision, float> ? maxImpulseWhenFloat : maxImpulseWhenDouble;
    if (!isInBounds(newStrokePhaseDetectionSettings.impulseDataArrayLength, static_cast<unsigned char>(3U), maxImpulseLength))
    {
        Log.errorln("Invalid impulse data array length, should be between 3 and %d", maxImpulseLength);

        return false;
    }

    if (!isInBounds(newStrokePhaseDetectionSettings.driveHandleForcesMaxCapacity, static_cast<unsigned char>(1U), std::numeric_limits<unsigned char>::max()))
    {
        Log.errorln("Invalid drive handle forces max capacity, should be between 1 and %d", std::numeric_limits<unsigned char>::max());

        return false;
    }

    return true;
}

void EEPROMService::initializeBaseSettings()
{
    if (!preferences.isKey(logLevelAddress))
    {
        Log.infoln("Setting LogLevel to default");
        preferences.putUChar(logLevelAddress, std::to_underlying(Configurations::defaultLogLevel));
    }

    if (!preferences.isKey(bleServiceFlagAddress))
    {
        Log.infoln("Setting BleServiceFlag to default");
        preferences.putUChar(bleServiceFlagAddress, std::to_underlying(Configurations::defaultBleServiceFlag));
    }

    if constexpr (Configurations::enableBluetoothDeltaTimeLogging)
    {
        if (!preferences.isKey(bluetoothDeltaTimeLoggingAddress))
        {
            Log.infoln("Setting Bluetooth deltaTime log location");
            preferences.putBool(bluetoothDeltaTimeLoggingAddress, Configurations::enableBluetoothDeltaTimeLogging);
        }
        logToBluetooth = preferences.getBool(bluetoothDeltaTimeLoggingAddress, Configurations::enableBluetoothDeltaTimeLogging);
        Log.verboseln("%s: %d", bluetoothDeltaTimeLoggingAddress, logToBluetooth);
    }

    if constexpr (Configurations::supportSdCardLogging && Configurations::sdCardChipSelectPin != GPIO_NUM_NC)
    {
        if (!preferences.isKey(sdCardLoggingAddress))
        {
            Log.infoln("Setting Sd Card log location");
            preferences.putBool(sdCardLoggingAddress, false);
        }
        logToSdCard = preferences.getBool(sdCardLoggingAddress, false);
        Log.verboseln("%s: %d", sdCardLoggingAddress, logToSdCard);
    }

    logLevel = ArduinoLogLevel{preferences.getUChar(logLevelAddress, std::to_underlying(Configurations::defaultLogLevel))};
    bleServiceFlag = BleServiceFlag{preferences.getUChar(bleServiceFlagAddress, std::to_underlying(Configurations::defaultBleServiceFlag))};

    Log.verboseln("%s: %d", logLevelAddress, std::to_underlying(logLevel));
    Log.verboseln("%s: %d", bleServiceFlagAddress, std::to_underlying(bleServiceFlag));
}

void EEPROMService::initializeMachineSettings()
{
    if (!preferences.isKey(flywheelInertiaAddress))
    {
        Log.infoln("Setting Flywheel Inertia to default");
        preferences.putFloat(flywheelInertiaAddress, RowerProfile::Defaults::flywheelInertia);
    }

    if (!preferences.isKey(concept2MagicNumberAddress))
    {
        Log.infoln("Setting Magic Constant to default");
        preferences.putFloat(concept2MagicNumberAddress, RowerProfile::Defaults::concept2MagicNumber);
    }

    if (!preferences.isKey(sprocketRadiusAddress))
    {
        Log.infoln("Setting Sprocket Radius to default");
        preferences.putFloat(sprocketRadiusAddress, RowerProfile::Defaults::sprocketRadius);
    }

    if (!preferences.isKey(impulsesPerRevolutionAddress))
    {
        Log.infoln("Setting Impulses Per Revolution to default");
        preferences.putUChar(impulsesPerRevolutionAddress, RowerProfile::Defaults::impulsesPerRevolution);
    }

    flywheelInertia = preferences.getFloat(flywheelInertiaAddress, RowerProfile::Defaults::flywheelInertia);
    concept2MagicNumber = preferences.getFloat(concept2MagicNumberAddress, RowerProfile::Defaults::concept2MagicNumber);
    sprocketRadius = preferences.getFloat(sprocketRadiusAddress, RowerProfile::Defaults::sprocketRadius);
    impulsesPerRevolution = preferences.getUChar(impulsesPerRevolutionAddress, RowerProfile::Defaults::impulsesPerRevolution);

    std::string inertiaFormatted{};
    const auto stringSize = 10U;
    inertiaFormatted.reserve(stringSize);
    // Workaround of ArduinoLog library float precision limitation and size issue with <format> header
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
    std::snprintf(inertiaFormatted.data(), stringSize, "%.5f", flywheelInertia);

    Log.verboseln("%s: %s", flywheelInertiaAddress, inertiaFormatted.c_str());
    Log.verboseln("%s: %F", concept2MagicNumberAddress, concept2MagicNumber);
    Log.verboseln("%s: %F", sprocketRadiusAddress, sprocketRadius);
    Log.verboseln("%s: %d", impulsesPerRevolutionAddress, impulsesPerRevolution);
}

void EEPROMService::initializeSensorSignalSettings()
{
    if (!preferences.isKey(rotationDebounceAddress))
    {
        Log.infoln("Setting Rotation Debounce Time to default");
        preferences.putUShort(rotationDebounceAddress, RowerProfile::Defaults::rotationDebounceTimeMin);
    }

    if (!preferences.isKey(rowingStoppedPeriodAddress))
    {
        Log.infoln("Setting Rowing Stopped Period to default");
        preferences.putUInt(rowingStoppedPeriodAddress, RowerProfile::Defaults::rowingStoppedThresholdPeriod);
    }

    rotationDebounceTimeMin = preferences.getUShort(rotationDebounceAddress, RowerProfile::Defaults::rotationDebounceTimeMin);
    rowingStoppedThresholdPeriod = preferences.getUInt(rowingStoppedPeriodAddress, RowerProfile::Defaults::rowingStoppedThresholdPeriod);

    Log.verboseln("%s: %d", rotationDebounceAddress, rotationDebounceTimeMin);
    Log.verboseln("%s: %d", rowingStoppedPeriodAddress, rowingStoppedThresholdPeriod);
}

void EEPROMService::initializeDragFactorSettings()
{
    if (!preferences.isKey(goodnessOfFitAddress))
    {
        Log.infoln("Setting Goodness of Fit Threshold to default");
        preferences.putFloat(goodnessOfFitAddress, RowerProfile::Defaults::goodnessOfFitThreshold);
    }

    if (!preferences.isKey(maxDragFactorRecoveryPeriodAddress))
    {
        Log.infoln("Setting Max Drag Factor Recovery Period to default");
        preferences.putUInt(maxDragFactorRecoveryPeriodAddress, RowerProfile::Defaults::maxDragFactorRecoveryPeriod);
    }

    if (!preferences.isKey(lowerDragFactorThresholdAddress))
    {
        Log.infoln("Setting Lower Drag Factor Threshold to default");
        preferences.putFloat(lowerDragFactorThresholdAddress, RowerProfile::Defaults::lowerDragFactorThreshold);
    }

    if (!preferences.isKey(upperDragFactorThresholdAddress))
    {
        Log.infoln("Setting Upper Drag Factor Threshold to default");
        preferences.putFloat(upperDragFactorThresholdAddress, RowerProfile::Defaults::upperDragFactorThreshold);
    }

    if (!preferences.isKey(dragCoefficientsArrayLengthAddress))
    {
        Log.infoln("Setting Drag Coefficients Array Length to default");
        preferences.putUChar(dragCoefficientsArrayLengthAddress, RowerProfile::Defaults::dragCoefficientsArrayLength);
    }

    goodnessOfFitThreshold = preferences.getFloat(goodnessOfFitAddress, RowerProfile::Defaults::goodnessOfFitThreshold);
    maxDragFactorRecoveryPeriod = preferences.getUInt(maxDragFactorRecoveryPeriodAddress, RowerProfile::Defaults::maxDragFactorRecoveryPeriod);
    lowerDragFactorThreshold = preferences.getFloat(lowerDragFactorThresholdAddress, RowerProfile::Defaults::lowerDragFactorThreshold);
    upperDragFactorThreshold = preferences.getFloat(upperDragFactorThresholdAddress, RowerProfile::Defaults::upperDragFactorThreshold);
    dragCoefficientsArrayLength = preferences.getUChar(dragCoefficientsArrayLengthAddress, RowerProfile::Defaults::dragCoefficientsArrayLength);

    Log.verboseln("%s: %F", goodnessOfFitAddress, goodnessOfFitThreshold);
    Log.verboseln("%s: %d", maxDragFactorRecoveryPeriodAddress, maxDragFactorRecoveryPeriod);
    Log.verboseln("%s: %F", lowerDragFactorThresholdAddress, lowerDragFactorThreshold);
    Log.verboseln("%s: %F", upperDragFactorThresholdAddress, upperDragFactorThreshold);
    Log.verboseln("%s: %d", dragCoefficientsArrayLengthAddress, dragCoefficientsArrayLength);
}

void EEPROMService::initializeStrokePhaseDetectionSettings()
{
    if (!preferences.isKey(strokeDetectionTypeAddress))
    {
        Log.infoln("Setting Stroke Detection Type to default");
        preferences.putUChar(strokeDetectionTypeAddress, std::to_underlying(RowerProfile::Defaults::strokeDetectionType));
    }

    if (!preferences.isKey(minimumPoweredTorqueAddress))
    {
        Log.infoln("Setting Minimum Powered Torque to default");
        preferences.putFloat(minimumPoweredTorqueAddress, RowerProfile::Defaults::minimumPoweredTorque);
    }

    if (!preferences.isKey(minimumDragTorqueAddress))
    {
        Log.infoln("Setting Minimum Drag Torque to default");
        preferences.putFloat(minimumDragTorqueAddress, RowerProfile::Defaults::minimumDragTorque);
    }

    if (!preferences.isKey(minimumRecoverySlopeAddress))
    {
        Log.infoln("Setting Minimum Recovery Slope to default");
        preferences.putFloat(minimumRecoverySlopeAddress, RowerProfile::Defaults::minimumRecoverySlope);
    }

    if (!preferences.isKey(minimumRecoveryTimeAddress))
    {
        Log.infoln("Setting Minimum Recovery Time to default");
        preferences.putUInt(minimumRecoveryTimeAddress, RowerProfile::Defaults::minimumRecoveryTime);
    }

    if (!preferences.isKey(minimumDriveTimeAddress))
    {
        Log.infoln("Setting Minimum Drive Time to default");
        preferences.putUInt(minimumDriveTimeAddress, RowerProfile::Defaults::minimumDriveTime);
    }

    if (!preferences.isKey(impulseDataArrayLengthAddress))
    {
        Log.infoln("Setting Impulse Data Array Length to default");
        preferences.putUChar(impulseDataArrayLengthAddress, RowerProfile::Defaults::impulseDataArrayLength);
    }

    if (!preferences.isKey(driveHandleForcesMaxCapacityAddress))
    {
        Log.infoln("Setting Drive Handle Forces Max Capacity to default");
        preferences.putUChar(driveHandleForcesMaxCapacityAddress, RowerProfile::Defaults::driveHandleForcesMaxCapacity);
    }

    strokeDetectionType = StrokeDetectionType{preferences.getUChar(strokeDetectionTypeAddress, std::to_underlying(RowerProfile::Defaults::strokeDetectionType))};
    minimumPoweredTorque = preferences.getFloat(minimumPoweredTorqueAddress, RowerProfile::Defaults::minimumPoweredTorque);
    minimumDragTorque = preferences.getFloat(minimumDragTorqueAddress, RowerProfile::Defaults::minimumDragTorque);
    minimumRecoverySlope = preferences.getFloat(minimumRecoverySlopeAddress, RowerProfile::Defaults::minimumRecoverySlope);
    minimumRecoveryTime = preferences.getUInt(minimumRecoveryTimeAddress, RowerProfile::Defaults::minimumRecoveryTime);
    minimumDriveTime = preferences.getUInt(minimumDriveTimeAddress, RowerProfile::Defaults::minimumDriveTime);
    impulseDataArrayLength = preferences.getUChar(impulseDataArrayLengthAddress, RowerProfile::Defaults::impulseDataArrayLength);
    driveHandleForcesMaxCapacity = preferences.getUChar(driveHandleForcesMaxCapacityAddress, RowerProfile::Defaults::driveHandleForcesMaxCapacity);

    Log.verboseln("%s: %d", strokeDetectionTypeAddress, std::to_underlying(strokeDetectionType));
    Log.verboseln("%s: %F", minimumPoweredTorqueAddress, minimumPoweredTorque);
    Log.verboseln("%s: %F", minimumDragTorqueAddress, minimumDragTorque);
    Log.verboseln("%s: %F", minimumRecoverySlopeAddress, minimumRecoverySlope);
    Log.verboseln("%s: %d", minimumRecoveryTimeAddress, minimumRecoveryTime);
    Log.verboseln("%s: %d", minimumDriveTimeAddress, minimumDriveTime);
    Log.verboseln("%s: %d", impulseDataArrayLengthAddress, impulseDataArrayLength);
    Log.verboseln("%s: %d", driveHandleForcesMaxCapacityAddress, driveHandleForcesMaxCapacity);
}
// IWYU pragma: no_include <format>
#pragma once
#include <vector>

#include "../utils/settings.model.h"
#include "./peripherals.controller.interface.h"

class IBluetoothController;
class ISdCardService;
class IEEPROMService;
class ILedService;
enum class LedColor : unsigned int;

class PeripheralsController final : public IPeripheralsController
{
    IBluetoothController &bluetoothController;
    ISdCardService &sdCardService;
    IEEPROMService &eepromService;
    ILedService &ledService;

    unsigned short rotationDebounceTimeMin = RowerProfile::Defaults::rotationDebounceTimeMin;
    unsigned int minimumRecoveryTime = RowerProfile::Defaults::minimumRecoveryTime;
    unsigned int minimumDriveTime = RowerProfile::Defaults::minimumDriveTime;

    unsigned int lastConnectedDeviceCheckTime = 0;

    std::vector<unsigned long> sdDeltaTimes;

    void updateLed(LedColor newLedColor);

public:
    PeripheralsController(IBluetoothController &_bluetoothController, ISdCardService &sdCardService, IEEPROMService &_eepromService, ILedService &_ledService);

    void begin() override;
    void update(unsigned char batteryLevel) override;
    void notifyBattery(unsigned char batteryLevel) override;
    void updateData(const RowingDataModels::RowingMetrics &data) override;
    void updateDeltaTime(unsigned long deltaTime) override;
    [[nodiscard]] bool isAnyDeviceConnected() const override;
};

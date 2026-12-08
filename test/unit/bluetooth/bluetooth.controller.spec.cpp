// IWYU pragma: no_include <format>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "catch2/catch_tostring.hpp"
#include "catch2/matchers/catch_matchers.hpp"
#include "catch2/matchers/catch_matchers_container_properties.hpp"
#include "catch2/matchers/catch_matchers_range_equals.hpp"
#include "fakeit.hpp"

#include "../include/Arduino.h"
#include "../include/NimBLEDevice.h"
#include "../include/esp_system.h"

#include "../../../src/peripherals/bluetooth/ble-metrics.model.h"
#include "../../../src/peripherals/bluetooth/ble-services/base-metrics.service.interface.h"
#include "../../../src/peripherals/bluetooth/ble-services/battery.service.interface.h"
#include "../../../src/peripherals/bluetooth/ble-services/device-info.service.interface.h"
#include "../../../src/peripherals/bluetooth/ble-services/extended-metrics.service.interface.h"
#include "../../../src/peripherals/bluetooth/ble-services/ota.service.interface.h"
#include "../../../src/peripherals/bluetooth/ble-services/settings.service.interface.h"
#include "../../../src/peripherals/bluetooth/ble.enums.h"
#include "../../../src/peripherals/bluetooth/bluetooth.controller.h"
#include "../../../src/peripherals/bluetooth/callbacks/connection-manager.callbacks.interface.h"
#include "../../../src/rower/stroke.model.h"
#include "../../../src/utils/EEPROM/EEPROM.service.interface.h"
#include "../../../src/utils/configuration.h"
#include "../../../src/utils/enums.h"
#include "../../../src/utils/ota-updater/ota-updater.service.interface.h"

using namespace fakeit;

TEST_CASE("BluetoothController", "[peripheral]")
{
    mockArduino.Reset();
    mockNimBLEServer.Reset();
    mockNimBLEAdvertising.Reset();
    mockNimBLEService.Reset();

    Mock<IEEPROMService> mockEEPROMService;
    Mock<IOtaUpdaterService> mockOtaUpdaterService;
    Mock<ISettingsBleService> mockSettingsBleService;
    Mock<IBatteryBleService> mockBatteryBleService;
    Mock<IDeviceInfoBleService> mockDeviceInfoBleService;
    Mock<IOtaBleService> mockOtaBleService;
    Mock<IBaseMetricsBleService> mockBaseMetricsBleService;
    Mock<IExtendedMetricBleService> mockExtendedMetricsBleService;
    Mock<IConnectionManagerCallbacks> mockConnectionManagerCallbacks;

    const auto serviceFlag = BleServiceFlag::CpsService;
    const auto minimumDeltaTimeMtu = 100;
    const RowingDataModels::RowingMetrics expectedData{
        .distance = 100,
        .lastRevTime = 2'000,
        .lastStrokeTime = 1'600,
        .strokeCount = 10,
        .driveDuration = 1'001,
        .recoveryDuration = 1'003,
        .avgStrokePower = 70,
        .dragCoefficient = 0.00001,
        .driveHandleForces = {1.1, 2.2, 100.1},
    };
    const std::vector<unsigned short> emptyClientIds{};

    Fake(Method(mockNimBLEServer, createServer));
    Fake(Method(mockNimBLEServer, advertiseOnDisconnect));
    Fake(Method(mockNimBLEServer, init));
    Fake(Method(mockNimBLEServer, setPower));
    Fake(Method(mockNimBLEServer, setSecurityAuth));
    Fake(Method(mockNimBLEServer, start));
    Fake(Method(mockNimBLEServer, sendServiceChangedIndication));

    When(Method(mockBatteryBleService, setup)).AlwaysReturn(&mockNimBLEService.get());
    When(Method(mockSettingsBleService, setup)).AlwaysReturn(&mockNimBLEService.get());
    When(Method(mockDeviceInfoBleService, setup)).AlwaysReturn(&mockNimBLEService.get());
    When(Method(mockOtaBleService, setup)).AlwaysReturn(&mockNimBLEService.get());
    When(Method(mockOtaBleService, getOtaTx)).AlwaysReturn(&mockNimBLECharacteristic.get());

    When(Method(mockBaseMetricsBleService, setup)).AlwaysReturn(&mockNimBLEService.get());
    When(Method(mockBaseMetricsBleService, getClientIds)).AlwaysReturn(emptyClientIds);

    When(Method(mockExtendedMetricsBleService, setup)).AlwaysReturn(&mockNimBLEService.get());
    When(Method(mockExtendedMetricsBleService, getHandleForcesClientIds)).AlwaysReturn(emptyClientIds);
    When(Method(mockExtendedMetricsBleService, getDeltaTimesClientIds)).AlwaysReturn(emptyClientIds);
    When(Method(mockExtendedMetricsBleService, getExtendedMetricsClientIds)).AlwaysReturn(emptyClientIds);
    When(Method(mockExtendedMetricsBleService, calculateMtu)).AlwaysReturn(0);
    Fake(Method(mockExtendedMetricsBleService, broadcastDeltaTimes));

    Fake(Method(mockNimBLEAdvertising, start));
    Fake(Method(mockNimBLEAdvertising, stop));
    Fake(Method(mockNimBLEAdvertising, setAppearance));
    Fake(Method(mockNimBLEAdvertising, addServiceUUID));
    Fake(Method(mockNimBLEAdvertising, setServiceData));
    Fake(Method(mockNimBLEAdvertising, setName));
    Fake(Method(mockNimBLEAdvertising, enableScanResponse));

    When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(serviceFlag);

    Fake(Method(mockOtaUpdaterService, begin));

    When(Method(mockArduino, esp_reset_reason)).AlwaysReturn(ESP_RST_POWERON);

    BluetoothController bluetoothController(mockEEPROMService.get(), mockOtaUpdaterService.get(), mockSettingsBleService.get(), mockBatteryBleService.get(), mockDeviceInfoBleService.get(), mockOtaBleService.get(), mockBaseMetricsBleService.get(), mockExtendedMetricsBleService.get(), mockConnectionManagerCallbacks.get());

    SECTION("update method")
    {
        const auto expectedDeltaTime = 10'000;

        When(Method(mockArduino, millis)).Return(0);
        bluetoothController.notifyNewMetrics(expectedData);
        mockBaseMetricsBleService.ClearInvocationHistory();

        SECTION("when there are subscribers and when last notification was send more than 1 seconds ago should notify with last available base metric")
        {
            const BleMetricsModel::BleMetricsData expectedBleData{
                .revTime = expectedData.lastRevTime,
                .previousRevTime = 0,
                .distance = expectedData.distance,
                .previousDistance = 0,
                .strokeTime = expectedData.lastStrokeTime,
                .previousStrokeTime = 0,
                .strokeCount = expectedData.strokeCount,
                .previousStrokeCount = 0,
                .avgStrokePower = expectedData.avgStrokePower,
                .dragCoefficient = expectedData.dragCoefficient,
            };

            When(Method(mockArduino, millis))
                .Return(1'001);
            When(Method(mockBaseMetricsBleService, getClientIds)).ReturnValCapt({0});
            Fake(Method(mockBaseMetricsBleService, broadcastBaseMetrics));

            bluetoothController.update();

            Verify(Method(mockBaseMetricsBleService, broadcastBaseMetrics)
                       .Matching([&expectedBleData](const BleMetricsModel::BleMetricsData &data)
                                 { return data.revTime == expectedBleData.revTime &&
                                          data.distance == expectedBleData.distance &&
                                          data.strokeTime == expectedBleData.strokeTime &&
                                          data.strokeCount == expectedBleData.strokeCount &&
                                          data.avgStrokePower == expectedBleData.avgStrokePower; }))
                .Once();
        }

        SECTION("not notify base metric when last notification was send less than 1 seconds ago")
        {
            When(Method(mockArduino, millis)).Return(999);
            When(Method(mockBaseMetricsBleService, getClientIds)).ReturnValCapt({0});

            bluetoothController.update();

            Verify(Method(mockBaseMetricsBleService, broadcastBaseMetrics)).Never();
        }

        SECTION("not notify base metric when there are no subscribers")
        {
            When(Method(mockArduino, millis)).Return(1'001);
            When(Method(mockBaseMetricsBleService, getClientIds)).Return(emptyClientIds);

            bluetoothController.update();

            Verify(Method(mockBaseMetricsBleService, broadcastBaseMetrics)).Never();
        }

        SECTION("wait another second after a repeated broadcast before notifying base metric again")
        {
            const std::vector<unsigned short> clientIds{0};

            When(Method(mockArduino, millis)).Return(1'001, 1'500);
            When(Method(mockBaseMetricsBleService, getClientIds)).AlwaysReturn(clientIds);
            Fake(Method(mockBaseMetricsBleService, broadcastBaseMetrics));

            bluetoothController.update();
            bluetoothController.update();

            Verify(Method(mockBaseMetricsBleService, broadcastBaseMetrics)).Once();
        }

        SECTION("broadcast deltaTimes when last notification was send more than 1 seconds ago and MTU is above minimum, clear vector and reserve memory based on MTU")
        {
            const auto blinkInterval = Configurations::ledBlinkFrequency + 1U;

            std::vector<std::vector<unsigned long>> notifiedDeltaTimes{};
            When(Method(mockArduino, millis)).Return(blinkInterval, blinkInterval);
            When(Method(mockExtendedMetricsBleService, getDeltaTimesClientIds)).AlwaysReturnValCapt({0});
            When(Method(mockExtendedMetricsBleService, calculateMtu)).AlwaysReturn(minimumDeltaTimeMtu);
            Fake(Method(mockExtendedMetricsBleService, broadcastDeltaTimes).Matching([&notifiedDeltaTimes](const std::vector<unsigned long> &deltaTimes)
                                                                                     {
                notifiedDeltaTimes.push_back(deltaTimes);

                return true; }));
            bluetoothController.notifyNewDeltaTime(expectedDeltaTime);

            bluetoothController.update();

            REQUIRE_THAT(notifiedDeltaTimes, Catch::Matchers::SizeIs(1));
            REQUIRE_THAT(notifiedDeltaTimes[0], Catch::Matchers::RangeEquals(std::vector<unsigned long>{expectedDeltaTime}));
            Verify(Method(mockExtendedMetricsBleService, broadcastDeltaTimes).Matching([](const std::vector<unsigned long> &deltaTimes)
                                                                                       { return deltaTimes.capacity() == minimumDeltaTimeMtu / sizeof(unsigned long) + 1U && deltaTimes.empty(); }))
                .Once();
        }

        SECTION("not broadcast deltaTimes when")
        {
            bluetoothController.notifyNewDeltaTime(expectedDeltaTime);

            SECTION("last notification was send less than 1 seconds ago")
            {
                When(Method(mockArduino, millis)).AlwaysReturn(999);
                When(Method(mockExtendedMetricsBleService, calculateMtu)).AlwaysReturn(minimumDeltaTimeMtu);
                When(Method(mockExtendedMetricsBleService, getDeltaTimesClientIds)).AlwaysReturnValCapt({0});
                bluetoothController.notifyNewDeltaTime(expectedDeltaTime);

                bluetoothController.update();

                Verify(Method(mockExtendedMetricsBleService, broadcastDeltaTimes)).Never();
            }

            SECTION("no client is connected")
            {
                When(Method(mockArduino, millis)).AlwaysReturn(1'001);
                When(Method(mockExtendedMetricsBleService, getDeltaTimesClientIds)).ReturnValCapt({0}).AlwaysReturn(emptyClientIds);
                When(Method(mockExtendedMetricsBleService, calculateMtu)).AlwaysReturn(minimumDeltaTimeMtu);
                bluetoothController.notifyNewDeltaTime(expectedDeltaTime);

                bluetoothController.update();

                Verify(Method(mockExtendedMetricsBleService, broadcastDeltaTimes)).Never();
            }

            SECTION("deltaTimes vector is empty")
            {
                When(Method(mockArduino, millis)).AlwaysReturn(1'001);
                When(Method(mockExtendedMetricsBleService, calculateMtu)).AlwaysReturn(minimumDeltaTimeMtu);
                When(Method(mockExtendedMetricsBleService, getDeltaTimesClientIds)).AlwaysReturnValCapt({0});

                bluetoothController.update();

                Verify(Method(mockExtendedMetricsBleService, broadcastDeltaTimes)).Never();
            }
        }
    }

    SECTION("startBLEServer method should start advertisement")
    {
        bluetoothController.startBLEServer();

        Verify(Method(mockNimBLEAdvertising, start)).Once();
    }

    SECTION("stopServer method should start advertisement")
    {
        bluetoothController.stopServer();

        Verify(Method(mockNimBLEAdvertising, stop)).Once();
    }

    SECTION("setup method")
    {
        auto cpsDeviceName = std::string(Configurations::deviceName);
        cpsDeviceName.append(" (CPS)");
        auto cscDeviceName = std::string(Configurations::deviceName);
        cscDeviceName.append(" (CSC)");
        auto ftmsDeviceName = std::string(Configurations::deviceName);
        ftmsDeviceName.append(" (FTMS)");

        SECTION("should initialize BLE with correct device name")
        {
            When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(BleServiceFlag::CpsService);

            bluetoothController.setup();

            Verify(Method(mockNimBLEServer, init).Using(cpsDeviceName)).Once();

            When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(BleServiceFlag::CscService);

            bluetoothController.setup();

            Verify(Method(mockNimBLEServer, init).Using(cscDeviceName)).Once();

            When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(BleServiceFlag::FtmsService);

            bluetoothController.setup();

            Verify(Method(mockNimBLEServer, init).Using(ftmsDeviceName)).Once();
        }

        SECTION("should set BLE power")
        {
            bluetoothController.setup();

            Verify(Method(mockNimBLEServer, setPower).Using(std::to_underlying(Configurations::bleSignalStrength))).Once();
        }

        SECTION("should set setSecurityAuth")
        {
            bluetoothController.setup();

            Verify(Method(mockNimBLEServer, setSecurityAuth).Using(true, false, false)).Once();
        }

        SECTION("should create server")
        {
            bluetoothController.setup();

            Verify(Method(mockNimBLEServer, createServer)).Once();
        }

        SECTION("should turn advertise on disconnect on BLE power")
        {
            bluetoothController.setup();

            Verify(Method(mockNimBLEServer, advertiseOnDisconnect).Using(true)).Once();
        }

        SECTION("should set server callback function")
        {
            bluetoothController.setup();

            REQUIRE(mockNimBLEServer.get().callbacks != nullptr);
            Verify(Method(mockNimBLEServer, createServer)).Once();
        }

        SECTION("should keep ownership of the server callbacks")
        {
            mockNimBLEServer.get().deleteCallbacks = true;

            bluetoothController.setup();

            REQUIRE_FALSE(mockNimBLEServer.get().deleteCallbacks);
        }

        SECTION("should create battery service and related characteristics")
        {
            Mock<NimBLEService> mockBatteryNimBLEService;

            When(Method(mockSettingsBleService, setup)).AlwaysReturn(&mockBatteryNimBLEService.get());

            bluetoothController.setup();

            Verify(Method(mockSettingsBleService, setup).Using(Ne(nullptr)));
        }

        SECTION("should setup base metrics service")
        {
            Mock<NimBLEService> mockBaseMetricsNimBLEService;

            When(Method(mockBaseMetricsBleService, setup)).AlwaysReturn(&mockBaseMetricsNimBLEService.get());

            bluetoothController.setup();

            Verify(Method(mockBaseMetricsBleService, setup).Using(Ne(nullptr), serviceFlag));
        }

        SECTION("should setup extended BLE metrics service")
        {
            Mock<NimBLEService> mockExtendedMetricsNimBLEService;

            When(Method(mockExtendedMetricsBleService, setup)).AlwaysReturn(&mockExtendedMetricsNimBLEService.get());

            bluetoothController.setup();

            Verify(Method(mockExtendedMetricsBleService, setup)).Once();
        }

        SECTION("should setup settings service")
        {
            Mock<NimBLEService> mockSettingsNimBLEService;

            When(Method(mockSettingsBleService, setup)).AlwaysReturn(&mockSettingsNimBLEService.get());

            bluetoothController.setup();

            Verify(Method(mockSettingsBleService, setup).Using(Ne(nullptr)));
        }

        SECTION("should start OTA")
        {
            Mock<NimBLEService> mockOtaService;
            Mock<NimBLECharacteristic> mockTxCharacteristic;
            Mock<NimBLECharacteristic> mockRxCharacteristic;

            When(Method(mockOtaBleService, setup)).AlwaysReturn(&mockOtaService.get());

            bluetoothController.setup();

            SECTION("BLE service")
            {
                Verify(Method(mockOtaBleService, setup)).Once();
                Verify(Method(mockNimBLEServer, start)).Once();
            }
            SECTION("service with the OtaBleService txCharacteristic")
            {
                Verify(Method(mockOtaUpdaterService, begin)).Once();
                Verify(Method(mockOtaBleService, getOtaTx)).Once();
            }
        }

        SECTION("should setup device information service")
        {
            Mock<NimBLEService> mockDeviceInfoNimBLEService;

            When(Method(mockDeviceInfoBleService, setup)).AlwaysReturn(&mockDeviceInfoNimBLEService.get());

            bluetoothController.setup();

            Verify(Method(mockDeviceInfoBleService, setup)).Once();
        }

        SECTION("should start server")
        {
            bluetoothController.setup();

            Verify(Method(mockNimBLEServer, start)).Once();
        }

        SECTION("should indicate Service Changed after starting the server when restarted by software")
        {
            When(Method(mockArduino, esp_reset_reason)).AlwaysReturn(ESP_RST_SW);

            bluetoothController.setup();

            Verify(Method(mockNimBLEServer, start) + Method(mockNimBLEServer, sendServiceChangedIndication)).Once();
        }

        SECTION("should not indicate Service Changed when started by")
        {
            SECTION("power-on")
            {
                bluetoothController.setup();

                Verify(Method(mockNimBLEServer, sendServiceChangedIndication)).Never();
            }

            SECTION("deep sleep wakeup")
            {
                When(Method(mockArduino, esp_reset_reason)).AlwaysReturn(ESP_RST_DEEPSLEEP);

                bluetoothController.setup();

                Verify(Method(mockNimBLEServer, sendServiceChangedIndication)).Never();
            }
        }

        SECTION("should setup correct appearance when")
        {
            SECTION("BleServiceFlag is CpsService")
            {
                When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(BleServiceFlag::CpsService);

                bluetoothController.setup();

                Verify(Method(mockNimBLEAdvertising, setName).Using(cpsDeviceName)).Once();
                Verify(Method(mockNimBLEAdvertising, setAppearance).Using(PSCSensorBleFlags::bleAppearanceCyclingPower)).Once();
                Verify(Method(mockNimBLEAdvertising, addServiceUUID).Using(PSCSensorBleFlags::cyclingPowerSvcUuid)).Once();
            }

            SECTION("BleServiceFlag is CscService")
            {
                When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(BleServiceFlag::CscService);

                bluetoothController.setup();

                Verify(Method(mockNimBLEAdvertising, setName).Using(cscDeviceName)).Once();
                Verify(Method(mockNimBLEAdvertising, setAppearance).Using(CSCSensorBleFlags::bleAppearanceCyclingSpeedCadence)).Once();
                Verify(Method(mockNimBLEAdvertising, addServiceUUID).Using(CSCSensorBleFlags::cyclingSpeedCadenceSvcUuid)).Once();
            }

            SECTION("BleServiceFlag is FtmsService")
            {
                const std::string ftmsType{
                    1U,
                    FTMSTypeField::RowerSupported,
                    FTMSTypeField::RowerSupported >> 8};
                When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(BleServiceFlag::FtmsService);

                bluetoothController.setup();

                Verify(Method(mockNimBLEAdvertising, setName).Using(ftmsDeviceName)).Once();
                Verify(Method(mockNimBLEAdvertising, addServiceUUID).Using(FTMSSensorBleFlags::ftmsSvcUuid)).Once();
                Verify(Method(mockNimBLEAdvertising, setServiceData).Using(FTMSSensorBleFlags::ftmsSvcUuid, ftmsType)).Once();
            }
        }

        SECTION("derive the advertisement name budgets from the packet layout")
        {
            STATIC_REQUIRE(AdvertisementPayload::maxNameSize == 29U);
            STATIC_REQUIRE(AdvertisementPayload::cyclingNameBudget == 18U);
            STATIC_REQUIRE(AdvertisementPayload::ftmsNameBudget == 15U);
        }

        SECTION("keep the device name in the advertisement when it fits for")
        {
            SECTION("CpsService")
            {
                REQUIRE(cpsDeviceName.size() <= AdvertisementPayload::cyclingNameBudget);
                When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(BleServiceFlag::CpsService);

                bluetoothController.setup();

                Verify(Method(mockNimBLEAdvertising, enableScanResponse)).Never();
                Verify(Method(mockNimBLEAdvertising, setName).Using(cpsDeviceName)).Once();
            }

            SECTION("CscService")
            {
                REQUIRE(cscDeviceName.size() <= AdvertisementPayload::cyclingNameBudget);
                REQUIRE(cscDeviceName.size() > AdvertisementPayload::ftmsNameBudget);
                When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(BleServiceFlag::CscService);

                bluetoothController.setup();

                Verify(Method(mockNimBLEAdvertising, enableScanResponse)).Never();
                Verify(Method(mockNimBLEAdvertising, setName).Using(cscDeviceName)).Once();
            }
        }

        SECTION("send the device name in the scan response when it does not fit the advertisement")
        {
            REQUIRE(ftmsDeviceName.size() > AdvertisementPayload::ftmsNameBudget);
            When(Method(mockEEPROMService, getBleServiceFlag)).AlwaysReturn(BleServiceFlag::FtmsService);

            bluetoothController.setup();

            Verify(Method(mockNimBLEAdvertising, enableScanResponse).Using(true) + Method(mockNimBLEAdvertising, setName).Using(ftmsDeviceName)).Once();
        }
    }

    SECTION("isAnyDeviceConnected method")
    {
        SECTION("should return true if at least one device is connected")
        {
            When(Method(mockConnectionManagerCallbacks, getConnectionCount)).AlwaysReturn(1);

            const auto isConnected = bluetoothController.isAnyDeviceConnected();

            REQUIRE(isConnected == true);
        }

        SECTION("should return false if no device is connected")
        {
            When(Method(mockConnectionManagerCallbacks, getConnectionCount)).AlwaysReturn(0);

            const auto isConnected = bluetoothController.isAnyDeviceConnected();

            REQUIRE(isConnected == false);
        }
    }
}

#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "catch2/catch_tostring.hpp"
#include "catch2/matchers/catch_matchers.hpp"
#include "catch2/matchers/catch_matchers_vector.hpp"
#include "fakeit.hpp"

#include "../../include/Arduino.h"
#include "../../include/NimBLEDevice.h"
#include "../../include/esp_err.h"

#include "../../../../src/peripherals/bluetooth/ble-metrics.model.h"
#include "../../../../src/peripherals/bluetooth/ble-services/base-metrics.service.h"
#include "../../../../src/peripherals/bluetooth/ble-services/settings.service.interface.h"
#include "../../../../src/peripherals/bluetooth/ble.enums.h"
#include "../../../../src/utils/EEPROM/EEPROM.service.interface.h"
#include "../../../../src/utils/enums.h"

using namespace fakeit;

TEST_CASE("BaseMetricsBleService", "[ble-service]")
{
    mockNimBLEServer.Reset();
    mockArduino.Reset();

    Mock<IEEPROMService> mockEEPROMService;
    Mock<ISettingsBleService> mockMockSettingsBleService;
    Mock<NimBLECharacteristic> mockBaseMetricsCharacteristic;
    Mock<NimBLECharacteristic> mockControlPointCharacteristic;
    Mock<NimBLEService> mockBaseMetricService;

    When(OverloadedMethod(mockNimBLEServer, createService, NimBLEService * (const unsigned short))).AlwaysReturn(&mockBaseMetricService.get());

    When(OverloadedMethod(mockBaseMetricService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))).AlwaysReturn(&mockBaseMetricsCharacteristic.get());

    Fake(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const unsigned int)));
    Fake(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const unsigned short)));
    Fake(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const unsigned char)));
    Fake(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 1U>)));
    Fake(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 8U>)));
    Fake(Method(mockBaseMetricsCharacteristic, setCallbacks));
    Fake(Method(mockControlPointCharacteristic, setCallbacks));

    SECTION("setup method")
    {
        BaseMetricsBleService baseMetricsBleService(mockMockSettingsBleService.get(), mockEEPROMService.get());

        SECTION("when BleServiceFlag::CpsService is passed should")
        {
            Mock<NimBLEService> mockCpsService;
            Mock<NimBLECharacteristic> mockCpsCharacteristic;

            When(OverloadedMethod(mockNimBLEServer, createService, NimBLEService * (const unsigned short)).Using(PSCSensorBleFlags::cyclingPowerSvcUuid)).AlwaysReturn(&mockCpsService.get());
            When(OverloadedMethod(mockCpsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))).AlwaysReturn(&mockCpsCharacteristic.get());
            When(OverloadedMethod(mockCpsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(PSCSensorBleFlags::pscControlPointUuid, Any())).AlwaysReturn(&mockControlPointCharacteristic.get());

            Fake(OverloadedMethod(mockCpsCharacteristic, setValue, void(const unsigned int)));
            Fake(OverloadedMethod(mockCpsCharacteristic, setValue, void(const unsigned char)));
            Fake(Method(mockCpsCharacteristic, setCallbacks));

            SECTION("setup CPS service")
            {
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CpsService);

                Verify(OverloadedMethod(mockNimBLEServer, createService, NimBLEService * (unsigned short)).Using(PSCSensorBleFlags::cyclingPowerSvcUuid)).Once();
            }

            SECTION("setup CPS measurement characteristic with correct parameters")
            {
                Mock<NimBLECharacteristic> mockCpsMeasurementCharacteristic;

                const unsigned int expectedMeasurementProperty = NIMBLE_PROPERTY::NOTIFY;

                When(OverloadedMethod(mockCpsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(PSCSensorBleFlags::pscMeasurementUuid, Any())).AlwaysReturn(&mockCpsMeasurementCharacteristic.get());
                Fake(Method(mockCpsMeasurementCharacteristic, setCallbacks));

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CpsService);

                Verify(
                    OverloadedMethod(mockCpsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(PSCSensorBleFlags::pscMeasurementUuid, expectedMeasurementProperty))
                    .Once();
                Verify(Method(mockCpsMeasurementCharacteristic, setCallbacks)).Once();
            }

            SECTION("setup CPS features characteristic with correct parameters")
            {
                const unsigned int expectedFlagsProperty = NIMBLE_PROPERTY::READ;

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CpsService);

                Verify(
                    OverloadedMethod(mockCpsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(PSCSensorBleFlags::pscFeatureUuid, expectedFlagsProperty))
                    .Once();
                Verify(OverloadedMethod(mockCpsCharacteristic, setValue, void(const unsigned int)).Using(PSCSensorBleFlags::pscFeaturesFlag)).Once();
            }

            SECTION("setup CPS sensor location characteristic with correct parameters")
            {
                const unsigned int expectedFlagsProperty = NIMBLE_PROPERTY::READ;

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CpsService);

                Verify(
                    OverloadedMethod(mockCpsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(CommonBleFlags::sensorLocationUuid, expectedFlagsProperty))
                    .Once();
                Verify(OverloadedMethod(mockCpsCharacteristic, setValue, void(const unsigned char)).Using(CommonBleFlags::sensorLocationFlag)).Once();
            }

            SECTION("setup CPS control point characteristic with correct parameters")
            {
                const unsigned int expectedControlPointProperty = NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::INDICATE;

                When(Method(mockControlPointCharacteristic, setCallbacks)).Do([&mockControlPointCharacteristic](NimBLECharacteristicCallbacks *callbacks)
                                                                              { mockControlPointCharacteristic.get().callbacks = callbacks; });

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CpsService);

                Verify(
                    OverloadedMethod(mockCpsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(PSCSensorBleFlags::pscControlPointUuid, expectedControlPointProperty))
                    .Once();

                REQUIRE(mockControlPointCharacteristic.get().callbacks != nullptr);
            }

            SECTION("set pscTask to the broadcastTask")
            {
                Fake(Method(mockArduino, xTaskCreatePinnedToCore));
                Fake(Method(mockArduino, vTaskDelete));
                Fake(OverloadedMethod(mockCpsCharacteristic, setValue, void(const std::array<unsigned char, 14U>)));
                Fake(Method(mockCpsCharacteristic, notify));
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CpsService);

                baseMetricsBleService.broadcastBaseMetrics({
                    .revTime = 1ULL,
                    .previousRevTime = 1ULL,
                    .distance = 1.0,
                    .previousDistance = 1.0,
                    .strokeTime = 1ULL,
                    .previousStrokeTime = 0ULL,
                    .strokeCount = 0,
                    .previousStrokeCount = 0,
                    .avgStrokePower = 0.0,
                    .dragCoefficient = 0.0,
                });

                Verify(OverloadedMethod(mockCpsCharacteristic, setValue, void(const std::array<unsigned char, 14U>))).Once();
            }
        }

        SECTION("when BleServiceFlag::CsCService is passed should")
        {
            Mock<NimBLEService> mockCscService;
            Mock<NimBLECharacteristic> mockCscCharacteristic;

            When(OverloadedMethod(mockNimBLEServer, createService, NimBLEService * (const unsigned short)).Using(CSCSensorBleFlags::cyclingSpeedCadenceSvcUuid)).AlwaysReturn(&mockCscService.get());
            When(OverloadedMethod(mockCscService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))).AlwaysReturn(&mockCscCharacteristic.get());
            When(OverloadedMethod(mockCscService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(CSCSensorBleFlags::cscControlPointUuid, Any())).AlwaysReturn(&mockControlPointCharacteristic.get());

            Fake(OverloadedMethod(mockCscCharacteristic, setValue, void(const unsigned short)));
            Fake(OverloadedMethod(mockCscCharacteristic, setValue, void(const unsigned char)));
            Fake(Method(mockCscCharacteristic, setCallbacks));

            SECTION("setup CSC service")
            {
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

                Verify(OverloadedMethod(mockNimBLEServer, createService, NimBLEService * (unsigned short)).Using(CSCSensorBleFlags::cyclingSpeedCadenceSvcUuid)).Once();
            }

            SECTION("setup CSC measurement characteristic with correct parameters")
            {
                Mock<NimBLECharacteristic> mockCscMeasurementCharacteristic;

                const unsigned int expectedMeasurementProperty = NIMBLE_PROPERTY::NOTIFY;

                When(OverloadedMethod(mockCscService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(CSCSensorBleFlags::cscMeasurementUuid, Any())).AlwaysReturn(&mockCscMeasurementCharacteristic.get());
                Fake(Method(mockCscMeasurementCharacteristic, setCallbacks));

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

                Verify(
                    OverloadedMethod(mockCscService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(CSCSensorBleFlags::cscMeasurementUuid, expectedMeasurementProperty))
                    .Once();
                Verify(Method(mockCscMeasurementCharacteristic, setCallbacks)).Once();
            }

            SECTION("setup CSC features characteristic with correct parameters")
            {
                const unsigned int expectedFlagsProperty = NIMBLE_PROPERTY::READ;

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

                Verify(
                    OverloadedMethod(mockCscService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(CSCSensorBleFlags::cscFeatureUuid, expectedFlagsProperty))
                    .Once();
                Verify(OverloadedMethod(mockCscCharacteristic, setValue, void(const unsigned short)).Using(CSCSensorBleFlags::cscFeaturesFlag)).Once();
            }

            SECTION("setup CSC sensor location characteristic with correct parameters")
            {
                const unsigned int expectedFlagsProperty = NIMBLE_PROPERTY::READ;

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

                Verify(
                    OverloadedMethod(mockCscService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(CommonBleFlags::sensorLocationUuid, expectedFlagsProperty))
                    .Once();
                Verify(OverloadedMethod(mockCscCharacteristic, setValue, void(const unsigned char)).Using(CommonBleFlags::sensorLocationFlag)).Once();
            }

            SECTION("setup CSC control point characteristic with correct parameters")
            {
                const unsigned int expectedControlPointProperty = NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::INDICATE;

                When(Method(mockControlPointCharacteristic, setCallbacks)).Do([&mockControlPointCharacteristic](NimBLECharacteristicCallbacks *callbacks)
                                                                              { mockControlPointCharacteristic.get().callbacks = callbacks; });

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

                Verify(
                    OverloadedMethod(mockCscService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(CSCSensorBleFlags::cscControlPointUuid, expectedControlPointProperty))
                    .Once();

                REQUIRE(mockControlPointCharacteristic.get().callbacks != nullptr);
            }

            SECTION("should return the created settings NimBLEService")
            {
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

                auto *const service = baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

                REQUIRE(service == &mockCscService.get());
            }

            SECTION("set cscTask to the broadcastTask")
            {
                Fake(Method(mockArduino, xTaskCreatePinnedToCore));
                Fake(Method(mockArduino, vTaskDelete));
                Fake(OverloadedMethod(mockCscCharacteristic, setValue, void(const std::array<unsigned char, 11U>)));
                Fake(Method(mockCscCharacteristic, notify));
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

                baseMetricsBleService.broadcastBaseMetrics(BleMetricsModel::BleMetricsData{
                    .revTime = 1ULL,
                    .previousRevTime = 1ULL,
                    .distance = 1.0,
                    .previousDistance = 1.0,
                    .strokeTime = 1ULL,
                    .previousStrokeTime = 0ULL,
                    .strokeCount = 0,
                    .previousStrokeCount = 0,
                    .avgStrokePower = 0.0,
                    .dragCoefficient = 0.0,
                });

                Verify(OverloadedMethod(mockCscCharacteristic, setValue, void(const std::array<unsigned char, 11U>))).Once();
            }
        }

        SECTION("when BleServiceFlag::FtmsService is passed should")
        {
            Mock<NimBLEService> mockFtmsService;
            Mock<NimBLECharacteristic> mockFtmsCharacteristic;
            Mock<NimBLECharacteristic> mockFtmsStatusCharacteristic;

            When(OverloadedMethod(mockNimBLEServer, createService, NimBLEService * (const unsigned short)).Using(FTMSSensorBleFlags::ftmsSvcUuid)).AlwaysReturn(&mockFtmsService.get());
            When(OverloadedMethod(mockFtmsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))).AlwaysReturn(&mockFtmsCharacteristic.get());
            When(OverloadedMethod(mockFtmsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(FTMSSensorBleFlags::ftmsControlPointUuid, Any())).AlwaysReturn(&mockControlPointCharacteristic.get());
            When(OverloadedMethod(mockFtmsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(FTMSSensorBleFlags::ftmsStatusUuid, Any())).AlwaysReturn(&mockFtmsStatusCharacteristic.get());

            Fake(OverloadedMethod(mockFtmsCharacteristic, setValue, void(const std::array<unsigned char, 8U>)));
            Fake(Method(mockFtmsCharacteristic, setCallbacks));
            Fake(OverloadedMethod(mockFtmsStatusCharacteristic, setValue, void(const unsigned char)));
            When(Method(mockFtmsStatusCharacteristic, getValue)).AlwaysReturn(NimBLEAttValue{static_cast<unsigned char>(0)});
            Fake(Method(mockFtmsStatusCharacteristic, notify));

            SECTION("setup FTMS service")
            {
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                Verify(OverloadedMethod(mockNimBLEServer, createService, NimBLEService * (unsigned short)).Using(FTMSSensorBleFlags::ftmsSvcUuid)).Once();
            }

            SECTION("setup FTMS rower data characteristic with correct parameters")
            {
                Mock<NimBLECharacteristic> mockFtmsMeasurementCharacteristic;

                const unsigned int expectedMeasurementProperty = NIMBLE_PROPERTY::NOTIFY;

                When(OverloadedMethod(mockFtmsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(FTMSSensorBleFlags::rowerDataUuid, Any())).AlwaysReturn(&mockFtmsMeasurementCharacteristic.get());
                Fake(Method(mockFtmsMeasurementCharacteristic, setCallbacks));

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                Verify(
                    OverloadedMethod(mockFtmsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(FTMSSensorBleFlags::rowerDataUuid, expectedMeasurementProperty))
                    .Once();
                Verify(Method(mockFtmsMeasurementCharacteristic, setCallbacks)).Once();
            }

            SECTION("setup FTMS features characteristic with correct parameters")
            {
                const unsigned int expectedFlagsProperty = NIMBLE_PROPERTY::READ;

                const std::array<unsigned char, 8U> expectedFeaturesValue = {
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsFeaturesFlag),
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsFeaturesFlag >> 8U),
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsFeaturesFlag >> 16U),
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsFeaturesFlag >> 24U),
                };

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                Verify(
                    OverloadedMethod(mockFtmsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(FTMSSensorBleFlags::ftmsFeaturesUuid, expectedFlagsProperty))
                    .Once();
                Verify(OverloadedMethod(mockFtmsCharacteristic, setValue, void(const std::array<unsigned char, 8U>)).Using(Eq(expectedFeaturesValue))).Once();
            }

            SECTION("setup FTMS control point characteristic with correct parameters")
            {
                const unsigned int expectedControlPointProperty = NIMBLE_PROPERTY::WRITE_NR | NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::INDICATE;

                When(Method(mockControlPointCharacteristic, setCallbacks)).Do([&mockControlPointCharacteristic](NimBLECharacteristicCallbacks *callbacks)
                                                                              { mockControlPointCharacteristic.get().callbacks = callbacks; });

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                Verify(
                    OverloadedMethod(mockFtmsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(FTMSSensorBleFlags::ftmsControlPointUuid, expectedControlPointProperty))
                    .Once();

                REQUIRE(mockControlPointCharacteristic.get().callbacks != nullptr);
            }

            SECTION("setup FTMS status characteristic with correct parameters")
            {
                const unsigned int expectedStatusProperty = NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY;

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                Verify(
                    OverloadedMethod(mockFtmsService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))
                        .Using(FTMSSensorBleFlags::ftmsStatusUuid, expectedStatusProperty))
                    .Once();
                Verify(OverloadedMethod(mockFtmsStatusCharacteristic, setValue, void(const unsigned char))
                           .Using(FTMSSensorBleFlags::ftmsStatusStopped))
                    .Once();
            }

            SECTION("should return the created service NimBLEService")
            {
                auto *const service = baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                REQUIRE(service == &mockFtmsService.get());
            }

            SECTION("set ftmsTask to the broadcastTask")
            {
                Fake(Method(mockArduino, xTaskCreatePinnedToCore));
                Fake(Method(mockArduino, vTaskDelete));
                Fake(OverloadedMethod(mockFtmsCharacteristic, setValue, void(const std::array<unsigned char, 14U>)));
                Fake(Method(mockFtmsCharacteristic, notify));
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                baseMetricsBleService.broadcastBaseMetrics(BleMetricsModel::BleMetricsData{
                    .revTime = 1ULL,
                    .previousRevTime = 1ULL,
                    .distance = 1.0,
                    .previousDistance = 1.0,
                    .strokeTime = 1ULL,
                    .previousStrokeTime = 0ULL,
                    .strokeCount = 0,
                    .previousStrokeCount = 0,
                    .avgStrokePower = 0.0,
                    .dragCoefficient = 0.0,
                });

                Verify(OverloadedMethod(mockFtmsCharacteristic, setValue, void(const std::array<unsigned char, 14U>))).Once();
            }
        }
    }

    SECTION("getClientIds method should get baseMetrics subscriber client ID list")
    {
        When(Method(mockBaseMetricsCharacteristic, setCallbacks)).Do([&mockBaseMetricsCharacteristic](NimBLECharacteristicCallbacks *callbacks)
                                                                     { mockBaseMetricsCharacteristic.get().callbacks = callbacks; })
            .Do([](NimBLECharacteristicCallbacks *) {});

        BaseMetricsBleService baseMetricsBleService(mockMockSettingsBleService.get(), mockEEPROMService.get());
        baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

        const std::vector<unsigned short> expectedClientIds{0, 1};
        std::ranges::for_each(expectedClientIds, [&mockBaseMetricsCharacteristic](const unsigned short clientId)
                              { mockBaseMetricsCharacteristic.get().subscribe(clientId, 1); });

        const auto clientIds = baseMetricsBleService.getClientIds();

        REQUIRE_THAT(clientIds, Catch::Matchers::Equals(expectedClientIds));
    }

    SECTION("broadcastBaseMetrics method should")
    {
        const auto secInMicroSec = 1e6L;
        BleMetricsModel::BleMetricsData metrics{
            .revTime = 40'000'000ULL,
            .previousRevTime = 30'000'000ULL,
            .distance = 400.01223,
            .previousDistance = 200.123123,
            .strokeTime = 40'000'000ULL,
            .previousStrokeTime = 30'000'000ULL,
            .strokeCount = 4,
            .previousStrokeCount = 2,
            .avgStrokePower = 100.11212,
            .dragCoefficient = 110 / 1e6,
        };

        const auto expectedStackSize = 2'528U;

        BaseMetricsBleService baseMetricsBleService(mockMockSettingsBleService.get(), mockEEPROMService.get());

        Fake(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 11U>)));
        Fake(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 14U>)));
        Fake(Method(mockBaseMetricsCharacteristic, notify));
        When(Method(mockBaseMetricsCharacteristic, getValue)).AlwaysReturn(NimBLEAttValue{static_cast<unsigned char>(0)});

        Fake(Method(mockArduino, xTaskCreatePinnedToCore));
        Fake(Method(mockArduino, vTaskDelete));

        SECTION("setup task pinned to core 0 with the correct stack size")
        {
            baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

            baseMetricsBleService.broadcastBaseMetrics(metrics);

            Verify(Method(mockArduino, xTaskCreatePinnedToCore).Using(Ne(nullptr), StrEq("notifyClients"), Eq(expectedStackSize), Ne(nullptr), Eq(1U), Any(), Eq(0))).Once();
        }

        SECTION("notify PSC with the correct binary data")
        {
            const unsigned short expectedRevTime = 40U * 2'048U % 65'536U;
            const auto expectedDistance = static_cast<unsigned int>(std::lround(metrics.distance));
            const unsigned short expectedStrokeTime = 40U * 1'024U;
            const auto expectedAvgStrokePower = static_cast<short>(std::lround(metrics.avgStrokePower));

            const auto length = 14U;
            std::array<unsigned char, length> expectedData = {
                static_cast<unsigned char>(PSCSensorBleFlags::pscMeasurementFeaturesFlag),
                static_cast<unsigned char>(PSCSensorBleFlags::pscMeasurementFeaturesFlag >> 8),

                static_cast<unsigned char>(expectedAvgStrokePower),
                static_cast<unsigned char>(expectedAvgStrokePower >> 8),

                static_cast<unsigned char>(expectedDistance),
                static_cast<unsigned char>(expectedDistance >> 8),
                static_cast<unsigned char>(expectedDistance >> 16),
                static_cast<unsigned char>(expectedDistance >> 24),
                static_cast<unsigned char>(expectedRevTime),
                static_cast<unsigned char>(expectedRevTime >> 8),

                static_cast<unsigned char>(metrics.strokeCount),
                static_cast<unsigned char>(metrics.strokeCount >> 8),
                static_cast<unsigned char>(expectedStrokeTime),
                static_cast<unsigned char>(expectedStrokeTime >> 8),
            };

            baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CpsService);

            baseMetricsBleService.broadcastBaseMetrics(metrics);

            Verify(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, length>)).Using(Eq(expectedData))).Once();
            Verify(Method(mockBaseMetricsCharacteristic, notify)).Once();
        }

        SECTION("notify CSC with the correct binary data")
        {
            const unsigned short expectedRevTime = 40U * 1'024U;
            const auto expectedDistance = static_cast<unsigned int>(std::lround(metrics.distance));
            const unsigned short expectedStrokeTime = 40U * 1'024U;

            const auto length = 11U;
            std::array<unsigned char, length> expectedData = {
                CSCSensorBleFlags::cscMeasurementFeaturesFlag,

                static_cast<unsigned char>(expectedDistance),
                static_cast<unsigned char>(expectedDistance >> 8),
                static_cast<unsigned char>(expectedDistance >> 16),
                static_cast<unsigned char>(expectedDistance >> 24),

                static_cast<unsigned char>(expectedRevTime),
                static_cast<unsigned char>(expectedRevTime >> 8),

                static_cast<unsigned char>(metrics.strokeCount),
                static_cast<unsigned char>(metrics.strokeCount >> 8),
                static_cast<unsigned char>(expectedStrokeTime),
                static_cast<unsigned char>(expectedStrokeTime >> 8),
            };

            baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

            baseMetricsBleService.broadcastBaseMetrics(metrics);

            Verify(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, length>)).Using(Eq(expectedData))).Once();
            Verify(Method(mockBaseMetricsCharacteristic, notify)).Once();
        }

        SECTION("send the last PSC wheel event time before the wrap as 65535 ticks")
        {
            std::array<unsigned char, 14U> payload{};
            When(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 14U>))).AlwaysDo([&payload](const std::array<unsigned char, 14U> value)
                                                                                                                                 { payload = value; });

            auto wrappedMetrics = metrics;
            wrappedMetrics.revTime = (65'535ULL * 1'000'000ULL + 500'000ULL) / 2'048ULL;

            baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CpsService);

            baseMetricsBleService.broadcastBaseMetrics(wrappedMetrics);

            CHECK(payload.at(8) == 0xFF);
            CHECK(payload.at(9) == 0xFF);
        }

        SECTION("wrap the PSC wheel event time at 65536 ticks of 1/2048 s")
        {
            std::array<unsigned char, 14U> payload{};
            When(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 14U>))).AlwaysDo([&payload](const std::array<unsigned char, 14U> value)
                                                                                                                                 { payload = value; });

            auto wrappedMetrics = metrics;
            wrappedMetrics.revTime = (65'535ULL * 1'000'000ULL + 500'000ULL) / 2'048ULL + 1ULL;

            baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CpsService);

            baseMetricsBleService.broadcastBaseMetrics(wrappedMetrics);

            CHECK(payload.at(8) == 0x00);
            CHECK(payload.at(9) == 0x00);
        }

        SECTION("send the last CSC event times before the wrap as 65535 ticks")
        {
            std::array<unsigned char, 11U> payload{};
            When(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 11U>))).AlwaysDo([&payload](const std::array<unsigned char, 11U> value)
                                                                                                                                 { payload = value; });

            auto wrappedMetrics = metrics;
            wrappedMetrics.revTime = (65'535ULL * 1'000'000ULL + 500'000ULL) / 1'024ULL;
            wrappedMetrics.strokeTime = (65'535ULL * 1'000'000ULL + 500'000ULL) / 1'024ULL;

            baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

            baseMetricsBleService.broadcastBaseMetrics(wrappedMetrics);

            CHECK(payload.at(5) == 0xFF);
            CHECK(payload.at(6) == 0xFF);
            CHECK(payload.at(9) == 0xFF);
            CHECK(payload.at(10) == 0xFF);
        }

        SECTION("wrap the CSC event times at 65536 ticks of 1/1024 s")
        {
            std::array<unsigned char, 11U> payload{};
            When(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 11U>))).AlwaysDo([&payload](const std::array<unsigned char, 11U> value)
                                                                                                                                 { payload = value; });

            auto wrappedMetrics = metrics;
            wrappedMetrics.revTime = (65'535ULL * 1'000'000ULL + 500'000ULL) / 1'024ULL + 1ULL;
            wrappedMetrics.strokeTime = (65'535ULL * 1'000'000ULL + 500'000ULL) / 1'024ULL + 1ULL;

            baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

            baseMetricsBleService.broadcastBaseMetrics(wrappedMetrics);

            CHECK(payload.at(5) == 0x00);
            CHECK(payload.at(6) == 0x00);
            CHECK(payload.at(9) == 0x00);
            CHECK(payload.at(10) == 0x00);
        }

        SECTION("notify FTMS with the correct binary data")
        {
            Mock<NimBLEService> mockFtmsBroadcastService;
            Mock<NimBLECharacteristic> mockFtmsBroadcastStatusCharacteristic;

            When(OverloadedMethod(mockNimBLEServer, createService, NimBLEService * (const unsigned short)).Using(FTMSSensorBleFlags::ftmsSvcUuid)).AlwaysReturn(&mockFtmsBroadcastService.get());
            When(OverloadedMethod(mockFtmsBroadcastService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))).AlwaysReturn(&mockBaseMetricsCharacteristic.get());
            When(OverloadedMethod(mockFtmsBroadcastService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(FTMSSensorBleFlags::ftmsControlPointUuid, Any())).AlwaysReturn(&mockControlPointCharacteristic.get());
            When(OverloadedMethod(mockFtmsBroadcastService, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(FTMSSensorBleFlags::ftmsStatusUuid, Any())).AlwaysReturn(&mockFtmsBroadcastStatusCharacteristic.get());

            Fake(OverloadedMethod(mockFtmsBroadcastStatusCharacteristic, setValue, void(const unsigned char)));
            When(Method(mockFtmsBroadcastStatusCharacteristic, getValue)).AlwaysReturn(NimBLEAttValue{FTMSSensorBleFlags::ftmsStatusStarted});
            Fake(Method(mockFtmsBroadcastStatusCharacteristic, notify));

            SECTION("when stroke rate is below UCHAR_MAX")
            {
                const auto distance = static_cast<unsigned int>(std::lround(metrics.distance / 100U));
                const auto avgStrokePower = static_cast<short>(std::lround(metrics.avgStrokePower));
                const auto dragFactor = static_cast<unsigned char>(std::lround(metrics.dragCoefficient * 1e6));
                const auto strokeRate = static_cast<unsigned char>(std::lroundl((metrics.strokeCount - metrics.previousStrokeCount) / ((metrics.strokeTime - metrics.previousStrokeTime) / secInMicroSec / 60U)));
                const auto pace500m = static_cast<unsigned short>(std::lroundl(500U / (((metrics.distance - metrics.previousDistance) / 100U) / ((metrics.revTime - metrics.previousRevTime) / secInMicroSec))));

                const auto length = 14U;
                std::array<unsigned char, length> expectedData = {
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsMeasurementFeaturesFlag),
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsMeasurementFeaturesFlag >> 8),

                    // Stroke rate is with a resolution of 0.5. While this works for a rower it will not work for a kayak erg (as kayak stroke rate can be up to 160spm)
                    static_cast<unsigned char>(strokeRate * 2),
                    static_cast<unsigned char>(metrics.strokeCount),
                    static_cast<unsigned char>(metrics.strokeCount >> 8),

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
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                baseMetricsBleService.broadcastBaseMetrics(metrics);

                Verify(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, length>)).Using(Eq(expectedData))).Once();
                Verify(Method(mockBaseMetricsCharacteristic, notify)).Once();
            }

            SECTION("when stroke rate with a resolution of 0.5 is above UCHAR_MAX")
            {
                BleMetricsModel::BleMetricsData metricsMaxStroke{
                    .revTime = 40'000'000ULL,
                    .previousRevTime = 30'000'000ULL,
                    .distance = 400.01223,
                    .previousDistance = 200.123123,
                    .strokeTime = 40'000'000ULL,
                    .previousStrokeTime = 30'000'000ULL,
                    .strokeCount = 24,
                    .previousStrokeCount = 2,
                    .avgStrokePower = 100.11212,
                    .dragCoefficient = 110 / 1e6,
                };

                const auto distance = static_cast<unsigned int>(std::lround(metricsMaxStroke.distance / 100U));
                const auto avgStrokePower = static_cast<short>(std::lround(metricsMaxStroke.avgStrokePower));
                const auto dragFactor = static_cast<unsigned short>(std::lround(metricsMaxStroke.dragCoefficient * 1e6));
                const auto pace500m = static_cast<unsigned short>(std::lroundl(500U / (((metricsMaxStroke.distance - metricsMaxStroke.previousDistance) / 100U) / ((metricsMaxStroke.revTime - metricsMaxStroke.previousRevTime) / secInMicroSec))));

                const auto length = 14U;
                std::array<unsigned char, length> expectedData = {
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsMeasurementFeaturesFlag),
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsMeasurementFeaturesFlag >> 8),

                    // Stroke rate is with a resolution of 0.5. While this works for a rower it will not work for a kayak erg (as kayak stroke rate can be up to 160spm)
                    static_cast<unsigned char>(UCHAR_MAX),
                    static_cast<unsigned char>(metricsMaxStroke.strokeCount),
                    static_cast<unsigned char>(metricsMaxStroke.strokeCount >> 8),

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
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                baseMetricsBleService.broadcastBaseMetrics(metricsMaxStroke);

                Verify(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, length>)).Using(Eq(expectedData))).Once();
                Verify(Method(mockBaseMetricsCharacteristic, notify)).Once();
            }

            SECTION("when pace is above the maximum of its field")
            {
                std::array<unsigned char, 14U> payload{};
                When(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 14U>))).AlwaysDo([&payload](const std::array<unsigned char, 14U> value)
                                                                                                                              { payload = value; });

                auto slowMetrics = metrics;
                slowMetrics.previousDistance = 400.0;
                slowMetrics.distance = 400.05;

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                baseMetricsBleService.broadcastBaseMetrics(slowMetrics);

                CHECK(payload.at(8) == 0xFF);
                CHECK(payload.at(9) == 0xFF);
            }

            SECTION("when pace is above the range of a long")
            {
                std::array<unsigned char, 14U> payload{};
                When(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, 14U>))).AlwaysDo([&payload](const std::array<unsigned char, 14U> value)
                                                                                                                              { payload = value; });

                auto backwardsMetrics = metrics;
                backwardsMetrics.previousRevTime = 40'000'000ULL;
                backwardsMetrics.revTime = 30'000'000ULL;
                backwardsMetrics.previousDistance = 400.0;
                backwardsMetrics.distance = 400.05;

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                baseMetricsBleService.broadcastBaseMetrics(backwardsMetrics);

                CHECK(payload.at(8) == 0xFF);
                CHECK(payload.at(9) == 0xFF);
            }

            SECTION("when in stopped state")
            {
                BleMetricsModel::BleMetricsData metricsStopped{
                    .revTime = 40'000'000ULL,
                    .previousRevTime = 40'000'000ULL,
                    .distance = 400.0,
                    .previousDistance = 400.0,
                    .strokeTime = 40'000'000ULL,
                    .previousStrokeTime = 40'000'000ULL,
                    .strokeCount = 10,
                    .previousStrokeCount = 10,
                    .avgStrokePower = 0.0,
                    .dragCoefficient = 110 / 1e6,
                };

                const auto distance = static_cast<unsigned int>(std::lround(metricsStopped.distance / 100U));
                const auto avgStrokePower = static_cast<short>(std::lround(metricsStopped.avgStrokePower));
                const auto dragFactor = static_cast<unsigned short>(std::lround(metricsStopped.dragCoefficient * 1e6));
                const auto strokeRate = static_cast<unsigned char>(0);
                const auto pace500m = static_cast<unsigned short>(0);

                const auto length = 14U;
                std::array<unsigned char, length> expectedData = {
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsMeasurementFeaturesFlag),
                    static_cast<unsigned char>(FTMSSensorBleFlags::ftmsMeasurementFeaturesFlag >> 8),

                    static_cast<unsigned char>(strokeRate * 2),
                    static_cast<unsigned char>(metricsStopped.strokeCount),
                    static_cast<unsigned char>(metricsStopped.strokeCount >> 8),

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
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);

                baseMetricsBleService.broadcastBaseMetrics(metricsStopped);

                Verify(OverloadedMethod(mockBaseMetricsCharacteristic, setValue, void(const std::array<unsigned char, length>)).Using(Eq(expectedData))).Once();
                Verify(Method(mockBaseMetricsCharacteristic, notify)).Once();
            }

            SECTION("notify status as Started when in stopped state and distance is greater than zero")
            {
                When(Method(mockFtmsBroadcastStatusCharacteristic, getValue)).AlwaysReturn(NimBLEAttValue{FTMSSensorBleFlags::ftmsStatusStopped});

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);
                baseMetricsBleService.broadcastBaseMetrics(metrics);

                Verify(OverloadedMethod(mockFtmsBroadcastStatusCharacteristic, setValue, void(const unsigned char)).Using(Eq(FTMSSensorBleFlags::ftmsStatusStarted))).Once();
                Verify(Method(mockFtmsBroadcastStatusCharacteristic, notify)).Once();
            }

            SECTION("do not notify status when already in started state")
            {
                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);
                baseMetricsBleService.broadcastBaseMetrics(metrics);

                Verify(Method(mockFtmsBroadcastStatusCharacteristic, notify)).Never();
            }

            SECTION("do not notify status when distance is zero")
            {
                BleMetricsModel::BleMetricsData metricsZeroDistance{
                    .revTime = 1ULL,
                    .previousRevTime = 1ULL,
                    .distance = 0.0,
                    .previousDistance = 0.0,
                    .strokeTime = 1ULL,
                    .previousStrokeTime = 0ULL,
                    .strokeCount = 0,
                    .previousStrokeCount = 0,
                    .avgStrokePower = 0.0,
                    .dragCoefficient = 0.0,
                };

                When(Method(mockFtmsBroadcastStatusCharacteristic, getValue)).AlwaysReturn(NimBLEAttValue{FTMSSensorBleFlags::ftmsStatusStopped});

                baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::FtmsService);
                baseMetricsBleService.broadcastBaseMetrics(metricsZeroDistance);

                Verify(Method(mockFtmsBroadcastStatusCharacteristic, notify)).Never();
            }
        }

        SECTION("delete task")
        {
            baseMetricsBleService.setup(&mockNimBLEServer.get(), BleServiceFlag::CscService);

            baseMetricsBleService.broadcastBaseMetrics(metrics);

            Verify(Method(mockArduino, vTaskDelete).Using(nullptr)).Once();
        }

        SECTION("trigger ESP_ERR_NOT_FOUND if BaseMetricsBleService setup() method was not called")
        {
            Fake(Method(mockArduino, abort));

            REQUIRE_THROWS(baseMetricsBleService.broadcastBaseMetrics(metrics));

            Verify(Method(mockArduino, abort).Using(ESP_ERR_NOT_FOUND)).Once();
            Verify(Method(mockArduino, xTaskCreatePinnedToCore)).Never();
        }
    }
}

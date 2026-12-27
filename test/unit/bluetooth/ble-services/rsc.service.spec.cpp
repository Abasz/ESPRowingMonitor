#include <algorithm>
#include <array>
#include <limits>

#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "fakeit.hpp"

#include "../../../../src/peripherals/bluetooth/ble-services/base-metrics.service.h"
#include "../../../../src/peripherals/bluetooth/ble-services/rsc.service.h"
#include "../../../../src/peripherals/bluetooth/ble-services/settings.service.interface.h"
#include "../../../../src/peripherals/bluetooth/ble.enums.h"
#include "../../../../src/utils/EEPROM/EEPROM.service.h"
#include "../../../../src/utils/EEPROM/EEPROM.service.interface.h"
#include "../../include/NimBLEDevice.h"
#include "../../include/Preferences.h"

using namespace fakeit;

TEST_CASE("RSC measurement encoding", "[rsc]")
{
    const std::array<unsigned char, 4U> expected{0x00, 0x55, 0x03, 0xAA};
    REQUIRE(RscService::encode(3.333333, 170) == expected);
    REQUIRE(RscService::runningMeasurement(3.333333, 1.0F) == expected);
    REQUIRE(RscService::runningMeasurement(3.333333 / 2, 2.0F) == expected);
    REQUIRE(RscService::encode(1.0 / 512, 170)[1] == 1); // round halfway up
    const std::array<unsigned char, 4U> saturated{0, 0xFF, 0xFF, 200};
    REQUIRE(RscService::runningMeasurement(1000, 1.0F) == saturated);
    REQUIRE(RSCSensorBleFlags::rscFeaturesFlag == 0);
    const std::array<unsigned char, 4U> zero{};
    for (const auto speed : {0.0, -1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()})
    {
        REQUIRE(RscService::runningMeasurement(speed, 1.0F) == zero);
        REQUIRE(RscService::encode(speed, 170) == zero);
    }
    REQUIRE(RscService::runningMeasurement(0.00001, 1.0F) == zero);
    for (const auto multiplier : {0.0F, -1.0F, 5.1F, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity()})
    {
        REQUIRE(RscService::runningMeasurement(3.333333, multiplier) == zero);
    }
}

TEST_CASE("RSC speed uses rowing distance and preserves recovery until inactivity", "[rsc]")
{
    RscSpeed speed;
    constexpr unsigned int timeout = 5000;
    REQUIRE(speed.updateSpeed(0, 0, 0, timeout) == 0);
    REQUIRE(speed.updateSpeed(1000, 3'000'000, 3000, timeout) == Catch::Approx(10.0 / 3));
    REQUIRE(speed.updateSpeed(1000, 3'000'000, 6000, timeout) == Catch::Approx(10.0 / 3));
    REQUIRE(speed.updateSpeed(1000, 3'000'000, 8000, timeout) == 0);
    REQUIRE(speed.updateSpeed(1000, 3'000'000, 9000, timeout) == 0);
    REQUIRE(speed.updateSpeed(1500, 5'000'000, 10000, timeout) == Catch::Approx(2.5));
    REQUIRE(speed.updateSpeed(0, 0, 11000, timeout) == 0); // workout reset
    REQUIRE(speed.updateSpeed(500, 2'000'000, 12000, timeout) == Catch::Approx(2.5));
    REQUIRE(speed.updateSpeed(std::numeric_limits<double>::quiet_NaN(), 0, 13000, timeout) == 0);
    REQUIRE(speed.updateSpeed(100, 1'000'000, 14000, timeout) == 0); // new baseline
    REQUIRE(speed.updateSpeed(-1, 0, 15000, timeout) == 0);
}

TEST_CASE("RSC speed averages complete strokes over six seconds", "[rsc]")
{
    RscSpeed speed;
    double distance = 0;
    speed.updateSpeed(0, 0, 0, 7000);
    // A three-second stroke: 4 m/s drive, 3 m/s transition, 2 m/s recovery.
    for (unsigned int second = 1; second <= 30; ++second)
    {
        distance += second % 3 == 1 ? 400 : second % 3 == 2 ? 300
                                                            : 200;
        const auto average = speed.updateSpeed(distance, second * 1'000'000ULL, second * 1000, 7000);
        if (second >= 6)
        {
            REQUIRE(average == Catch::Approx(3.0));
        }
    }
    // Stops still bypass smoothing, then a new workout cannot inherit old speed.
    REQUIRE(speed.updateSpeed(distance, 30'000'000, 37000, 7000) == 0);
    REQUIRE(speed.updateSpeed(distance + 200, 31'000'000, 38000, 7000) == Catch::Approx(2.0));
}

TEST_CASE("RSC smoothing weights irregular sample durations and expires old speed", "[rsc]")
{
    RscSpeed speed;
    speed.updateSpeed(0, 0, 0, 10000);
    REQUIRE(speed.updateSpeed(400, 1'000'000, 1000, 10000) == Catch::Approx(4.0));
    REQUIRE(speed.updateSpeed(900, 3'000'000, 3000, 10000) == Catch::Approx(3.0));
    REQUIRE(speed.updateSpeed(3000, 10'000'000, 10000, 10000) == Catch::Approx(3.0));
    REQUIRE(speed.updateSpeed(3600, 16'000'000, 16000, 10000) == Catch::Approx(1.0));
    REQUIRE(speed.updateSpeed(0, 0, 17000, 10000) == 0);
    REQUIRE(speed.updateSpeed(200, 1'000'000, 18000, 10000) == Catch::Approx(2.0));
}

TEST_CASE("RSC inactivity handles millis wraparound", "[rsc]")
{
    RscSpeed speed;
    const auto nearWrap = std::numeric_limits<unsigned int>::max() - 1000;
    speed.updateSpeed(0, 0, nearWrap, 5000);
    REQUIRE(speed.updateSpeed(300, 1'000'000, nearWrap + 500, 5000) == 3);
    REQUIRE(speed.updateSpeed(300, 1'000'000, 1000, 5000) == 3);
    REQUIRE(speed.updateSpeed(300, 1'000'000, 5000, 5000) == 0);
}

TEST_CASE("RSC mode creates standard characteristics and sends zero notifications", "[rsc]")
{
    Mock<NimBLEServer> server;
    Mock<NimBLEService> service;
    Mock<NimBLECharacteristic> characteristic;
    Mock<IEEPROMService> eeprom;
    Mock<ISettingsBleService> settings;
    When(OverloadedMethod(server, createService, NimBLEService * (const unsigned short))).AlwaysReturn(&service.get());
    When(OverloadedMethod(service, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))).AlwaysReturn(&characteristic.get());
    Fake(Method(characteristic, setCallbacks));
    Fake(OverloadedMethod(characteristic, setValue, void(const unsigned short)));
    Fake(Method(characteristic, notify));
    std::array<unsigned char, 4U> payload{1, 1, 1, 1};
    When(OverloadedMethod(characteristic, setValue, void(const unsigned char *, size_t))).AlwaysDo([&](const unsigned char *data, size_t length)
                                                                                                   {
        REQUIRE(length == payload.size());
        std::copy_n(data, length, payload.begin()); });
    When(Method(eeprom, getRunningSpeedMultiplier)).AlwaysReturn(1.0F);
    BaseMetricsBleService base(settings.get(), eeprom.get());
    REQUIRE(base.setup(&server.get(), BleServiceFlag::RscService) == &service.get());
    Verify(OverloadedMethod(server, createService, NimBLEService * (const unsigned short)).Using(0x1814)).Once();
    Verify(OverloadedMethod(service, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(0x2A53, NIMBLE_PROPERTY::NOTIFY)).Once();
    Verify(OverloadedMethod(service, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int)).Using(0x2A54, NIMBLE_PROPERTY::READ)).Once();
    Verify(OverloadedMethod(service, createCharacteristic, NimBLECharacteristic * (const unsigned short, const unsigned int))).Exactly(2);
    Verify(OverloadedMethod(characteristic, setValue, void(const unsigned short)).Using(0)).Once();
    base.broadcastBaseMetrics({});
    base.broadcastBaseMetrics({});
    REQUIRE(payload == std::array<unsigned char, 4U>{});
    Verify(Method(characteristic, notify)).Exactly(2);
    BleMetricsModel::BleMetricsData data{};
    data.rowingSpeed = 3.333333;
    base.broadcastBaseMetrics(data);
    REQUIRE(payload == std::array<unsigned char, 4U>{0, 0x55, 3, 170});
}

TEST_CASE("RSC configuration preserves existing mode identifiers and validates multiplier", "[rsc]")
{
    STATIC_REQUIRE(static_cast<unsigned char>(BleServiceFlag::CpsService) == 0);
    STATIC_REQUIRE(static_cast<unsigned char>(BleServiceFlag::CscService) == 1);
    STATIC_REQUIRE(static_cast<unsigned char>(BleServiceFlag::FtmsService) == 2);
    STATIC_REQUIRE(static_cast<unsigned char>(BleServiceFlag::RscService) == 3);
    Mock<Preferences> preferences;
    When(Method(preferences, putUChar)).AlwaysReturn(1);
    When(Method(preferences, putFloat)).AlwaysReturn(1);
    EEPROMService eeprom(preferences.get());
    REQUIRE(eeprom.getRunningSpeedMultiplier() == 0.75F);
    eeprom.setBleServiceFlag(BleServiceFlag::RscService);
    REQUIRE(eeprom.getBleServiceFlag() == BleServiceFlag::RscService);
    Verify(Method(preferences, putUChar).Using(StrEq("bleService"), 3)).Once();
    eeprom.setRunningSpeedMultiplier(1.5F);
    REQUIRE(eeprom.getRunningSpeedMultiplier() == 1.5F);
    Verify(Method(preferences, putFloat).Using(StrEq("runSpeedMult"), 1.5F)).Once();
    for (const auto multiplier : {0.0F, -1.0F, 5.1F, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity()})
    {
        eeprom.setRunningSpeedMultiplier(multiplier);
        REQUIRE(eeprom.getRunningSpeedMultiplier() == 1.5F);
    }
    Verify(Method(preferences, putFloat)).Once();
}

#pragma once

#include <array>

#include "../ble-metrics.model.h"

class NimBLECharacteristicCallbacks;
class NimBLECharacteristic;
class NimBLEServer;
class NimBLEService;

// Tracks current rowing speed independently of BLE subscriptions.
class RscSpeed
{
    struct SpeedSample
    {
        double distance;
        unsigned long long revTime;
    };
    static constexpr unsigned long long smoothingPeriod = 6'000'000;
    std::array<SpeedSample, 32U> samples{};
    unsigned int sampleBegin = 0;
    unsigned int sampleCount = 0;

    void resetSamples(double distance, unsigned long long revTime);
    double smoothSpeed(double distance, unsigned long long revTime);

    bool initialized = false;
    double previousDistance = 0;
    unsigned long long previousRevTime = 0;
    unsigned int lastProgressTime = 0;
    double rowingSpeed = 0;

public:
    // Distance in centimetres, time in microseconds, as in FTMS.
    double updateSpeed(double distance, unsigned long long revTime, unsigned int now, unsigned int inactivityTimeoutMs);
};

// Basic RSC only: optional distance, stride length, status and calibration are absent.
class RscService
{
    NimBLECharacteristic *measurement = nullptr;

public:
    NimBLEService *setup(NimBLEServer *server, NimBLECharacteristicCallbacks *callbacks);
    void broadcast(const BleMetricsModel::BleMetricsData &data, float multiplier);
    [[nodiscard]] static std::array<unsigned char, 4U> encode(double speed, unsigned char cadence);
    [[nodiscard]] static std::array<unsigned char, 4U> runningMeasurement(double rowingSpeed, float multiplier);
};

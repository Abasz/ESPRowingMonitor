#include <array>
#include <cstdio>

#include <fakeit.hpp>

#include "esp_err.h"
#include "esp_mac.h"

#include "ArduinoLog.h"

#include "./globals.h"

fakeit::Mock<Globals> mockGlobals;

void setupRotationCapture()
{
    mockGlobals.get().setupRotationCapture();
}

void attachRotationInterrupt()
{
    mockGlobals.get().attachRotationInterrupt();
}

void detachRotationInterrupt()
{
    mockGlobals.get().detachRotationInterrupt();
}

void restartWithDelay(const unsigned long delayMs)
{
    mockGlobals.get().restartWithDelay(delayMs);
}

std::string generateSerial()
{
    const unsigned char macAddressLength = 6U;
    std::array<unsigned char, macAddressLength> mac{};

    const esp_err_t err = esp_read_mac(mac.data(), ESP_MAC_BT);
    if (err != ESP_OK)
    {
        Log.errorln("Failed to read MAC address: %d - (%s)", err, esp_err_to_name(err));

        return "000000";
    }

    const unsigned char addressStringSize = 6;
    std::string serial;
    serial.resize(addressStringSize);

    // Most efficient way to format without memory size issue with <format> header
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
    std::snprintf(serial.data(), addressStringSize + 1,
             "%02X%02X%02X",
             mac.at(3), mac.at(4), mac.at(5));

    return serial;
}
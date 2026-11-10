#pragma once

#include <cstddef>
#include <span>
#include <vector>

#include "./ota-updater.service.interface.h"

class NimBLECharacteristic;

enum class OtaResponseOpCodes : unsigned char;

class OtaUpdaterService final : public IOtaUpdaterService
{
    NimBLECharacteristic *otaTxCharacteristic = nullptr;

    std::vector<unsigned char> buffer;
    unsigned short mtu = 512;
    const unsigned char blePackageHeaderSize = 3;
    const unsigned char bufferCapacity = 40;

    void handleBegin(std::span<const unsigned char> payload);
    void handlePackage(std::span<const unsigned char> payload);
    void handleEnd(std::span<const unsigned char> payload);
    void handleInstall();
    void handleError(OtaResponseOpCodes errorCode);
    void send(unsigned char head);
    void send(const unsigned char *data, std::size_t messageLength);
    void setMtu(unsigned short newMtu);
    void terminateUpload();
    void flushBuffer();

public:
    [[nodiscard]] bool isUpdating() const override;
    void onData(const NimBLEAttValue &data, unsigned short newMtu) override;
    void begin(NimBLECharacteristic *otaTxCharacteristic) override;
};
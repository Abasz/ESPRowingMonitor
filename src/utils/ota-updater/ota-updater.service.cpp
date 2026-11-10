#include <array>
#include <cstring>
#include <iterator>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "ArduinoLog.h"
#include "NimBLEDevice.h"
#include "Update.h"

#include "globals.h"

#include "./ota-updater.service.h"

#include "../../peripherals/bluetooth/ble.enums.h"

bool OtaUpdaterService::isUpdating() const
{
    return Update.isRunning();
}

void OtaUpdaterService::onData(const NimBLEAttValue &data, const unsigned short newMtu)
{
    if (otaTxCharacteristic == nullptr)
    {
        Log.warningln("OTA BLE Service has not been started");

        return;
    }

    Log.verboseln("OTA onData message length: %d", data.size());

    if (data.size() < 1)
    {
        handleError(OtaResponseOpCodes::IncorrectFormat);

        return;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    const auto requestCode = OtaRequestOpCodes{data[0]};

    Log.verboseln("OTA onData request code: %d", std::to_underlying(requestCode));

    switch (requestCode)
    {
    case OtaRequestOpCodes::Begin:
    {
        setMtu(newMtu);
        handleBegin(std::span<const unsigned char>(data.data(), data.size()).subspan(1));
    }
    break;
    case OtaRequestOpCodes::Package:
    {
        handlePackage(std::span<const unsigned char>(data.data(), data.size()).subspan(1));
    }
    break;
    case OtaRequestOpCodes::End:
    {
        handleEnd(std::span<const unsigned char>(data.data(), data.size()).subspan(1));
    }
    break;
    case OtaRequestOpCodes::Abort:
        terminateUpload();
        send(std::to_underlying(OtaResponseOpCodes::Ok));
        break;
    default:
        handleError(OtaResponseOpCodes::IncorrectFormat);
        break;
    }
}

void OtaUpdaterService::begin(NimBLECharacteristic *newOtaTxCharacteristic)
{
    otaTxCharacteristic = newOtaTxCharacteristic;
}

void OtaUpdaterService::handleBegin(const std::span<const unsigned char> payload)
{
    if (isUpdating())
    {
        terminateUpload();
    }

    if (payload.size() != sizeof(unsigned int))
    {
        handleError(OtaResponseOpCodes::IncorrectFormat);

        return;
    }

    unsigned int firmwareLength{};
    std::memcpy(&firmwareLength, payload.data(), sizeof(firmwareLength));

    Log.infoln("Begin OTA firmware update (size: %d)", firmwareLength);

    if (!Update.begin(firmwareLength))
    {
        const auto otaErrorCode = Update.getError();
        Log.warningln("OTA begin error: %s", Update.errorString());

        terminateUpload();

        switch (otaErrorCode)
        {
        case UPDATE_ERROR_SIZE:
            handleError(OtaResponseOpCodes::IncorrectFirmwareSize);
            return;
        case UPDATE_ERROR_NO_PARTITION:
            handleError(OtaResponseOpCodes::InternalStorageError);
            return;
        default:
            handleError(OtaResponseOpCodes::NotOk);
            return;
        }
    }

    const unsigned short perPackageDataSize = mtu - blePackageHeaderSize - sizeof(OtaRequestOpCodes);
    unsigned int bufferSize = perPackageDataSize * bufferCapacity;

    Log.verboseln("OTA MTU size: %d; Attribute size: %d; buffer size: %d", mtu, perPackageDataSize, bufferSize);
    buffer.reserve(bufferSize);

    const auto length = 9U;
    std::array<unsigned char, length> response = {
        std::to_underlying(OtaResponseOpCodes::Ok),
        static_cast<unsigned char>(perPackageDataSize),
        static_cast<unsigned char>(perPackageDataSize >> 8),
        static_cast<unsigned char>(perPackageDataSize >> 16),
        static_cast<unsigned char>(perPackageDataSize >> 24),

        static_cast<unsigned char>(bufferSize),
        static_cast<unsigned char>(bufferSize >> 8),
        static_cast<unsigned char>(bufferSize >> 16),
        static_cast<unsigned char>(bufferSize >> 24),
    };

    send(response.data(), sizeof(response));

    Log.verboseln("Detach rotation interrupt pin");
    detachRotationInterrupt();
}

void OtaUpdaterService::handlePackage(const std::span<const unsigned char> payload)
{
    if (!isUpdating())
    {
        handleError(OtaResponseOpCodes::NotOk);

        return;
    }

    Log.verboseln("OTA current buffer size: %d", buffer.size());

    unsigned short perPackageDataSize = mtu - blePackageHeaderSize - sizeof(OtaRequestOpCodes);
    unsigned int bufferSize = perPackageDataSize * bufferCapacity;

    buffer.insert(std::cend(buffer), std::cbegin(payload), std::cend(payload));

    if (buffer.size() >= bufferSize)
    {
        flushBuffer();

        if (Update.hasError())
        {
            Log.warningln("OTA error while writing to Update Partition: %s", Update.errorString());
            Update.abort();

            handleError(Update.getError() == UPDATE_ERROR_MAGIC_BYTE ? OtaResponseOpCodes::ChecksumError : OtaResponseOpCodes::InternalStorageError);

            return;
        }

        send(std::to_underlying(OtaResponseOpCodes::Ok));

        Log.verboseln("OTA progress: %d/%d, remaining: %d", Update.size(), Update.progress(), Update.remaining());
    }
}

void OtaUpdaterService::handleEnd(const std::span<const unsigned char> payload)
{
    if (!isUpdating())
    {
        handleError(OtaResponseOpCodes::NotOk);

        return;
    }

    if (payload.size() != ESP_ROM_MD5_DIGEST_LEN)
    {
        handleError(OtaResponseOpCodes::IncorrectFormat);

        return;
    }

    const std::string hexChars = "0123456789abcdef";

    std::string md5Hex;
    md5Hex.reserve(ESP_ROM_MD5_DIGEST_LEN * 2UL);

    for (unsigned char byte : payload)
    {
        // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
        md5Hex += hexChars[byte >> 4];
        md5Hex += hexChars[byte & 0x0F];
        // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    }

    Log.verboseln("OTA setting MD5 hash to %s", md5Hex.c_str());
    Update.setMD5(md5Hex.c_str());

    flushBuffer();

    handleInstall();
}

void OtaUpdaterService::handleInstall()
{
    if (!Update.end(false))
    {

        Log.warningln("OTA install error: %s", Update.errorString());

        handleError(Update.getError() == UPDATE_ERROR_MD5 ? OtaResponseOpCodes::ChecksumError : OtaResponseOpCodes::NotOk);

        return;
    }

    send(std::to_underlying(OtaResponseOpCodes::Ok));

    Log.infoln("OTA installed, restarting device...");

    constexpr unsigned long restartDelayMs = 500UL;
    restartWithDelay(restartDelayMs);
}

void OtaUpdaterService::handleError(OtaResponseOpCodes errorCode)
{
    send(std::to_underlying(errorCode));
}

void OtaUpdaterService::send(unsigned char head)
{
    send(&head, 1);
}

void OtaUpdaterService::send(const unsigned char *data, std::size_t messageLength)
{
    otaTxCharacteristic->setValue(data, messageLength);
    otaTxCharacteristic->notify();
}

void OtaUpdaterService::setMtu(const unsigned short newMtu = 512)
{
    if (isUpdating())
    {
        return;
    }

    mtu = newMtu;
}

void OtaUpdaterService::terminateUpload()
{
    Log.infoln("Terminating OTA Update");

    buffer = std::vector<unsigned char>();
    Update.abort();

    attachRotationInterrupt();
}

void OtaUpdaterService::flushBuffer()
{
    if (buffer.empty())
    {
        return;
    }

    Update.write(buffer.data(), buffer.size());
    buffer.clear();
}
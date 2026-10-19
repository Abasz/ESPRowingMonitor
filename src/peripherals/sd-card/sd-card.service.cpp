#include <string>
#include <vector>

#include "Arduino.h"
#include "ArduinoLog.h"

#include "./sd-card.service.h"

#include "../../utils/configuration.h"

namespace
{
    constexpr unsigned long sdCardSpiClockMhz = 26UL;
}

SdCardService::SdCardService() : sdCardTaskParameters{
                                     .logFile = logFile,
                                     .deltaTimes = {},
                                 }
{
}

SdCardService::~SdCardService()
{
    Log.verboseln("Closing SD Card");

    logFile.close();
    sd.end();
}

void SdCardService::setup()
{
    Log.verboseln("Initialize SD card");
    initSdCard();
}

void SdCardService::initSdCard()
{
    if (!sd.begin(SdSpiConfig(Configurations::sdCardChipSelectPin, SHARED_SPI, SD_SCK_MHZ(sdCardSpiClockMhz))))
    {
        Log.errorln("Error while initializing SD Card. May be its not mounted?");

        sd.end();

        return;
    }

    int rootFileCount = 0U;
    auto root = sd.open("/", O_RDONLY);
    if (!root.isOpen())
    {
        Log.errorln("Error while opening root");

        root.close();
        sd.end();

        return;
    }

    while (logFile.openNext(&root, O_RDONLY))
    {
        rootFileCount++;
        logFile.close();
    }
    root.close();

    Log.verboseln("Number of files in root: %d", rootFileCount);

    std::string fileName = std::to_string(rootFileCount);
    fileName.append(".txt");

    if (!logFile.open(fileName.c_str(), O_WRITE | O_CREAT | O_AT_END))
    {
        Log.errorln("Error while creating logfile");

        sd.end();

        return;
    }

    Log.infoln("Logfile %d.txt was opened", rootFileCount);
}

void SdCardService::saveDeltaTimeTask(void *parameters)
{
    {
        const auto *const params = static_cast<const SdCardService::SdCardTaskParameters *>(parameters);
        // Copy before the slow SD writes, as the next save overwrites the shared parameters
        const auto deltaTimes = params->deltaTimes;

        if (params->logFile)
        {
            for (const auto &deltaTime : deltaTimes)
            {
                params->logFile.println(deltaTime);
            }
            const auto safeFlushPeriod = 30'000U;
            if (deltaTimes.back() > safeFlushPeriod)
            {
                params->logFile.flush();
            }
        }
    }
    vTaskDelete(nullptr);
}

void SdCardService::saveDeltaTime(const std::vector<unsigned long> &deltaTimes)
{
    if (deltaTimes.empty() || !logFile)
    {
        return;
    }

    sdCardTaskParameters.deltaTimes = deltaTimes;

    const auto stackCoreSize = 2'048U;

    const auto result = xTaskCreatePinnedToCore(
        saveDeltaTimeTask,
        "saveDeltaTimeTask",
        stackCoreSize,
        &sdCardTaskParameters,
        1,
        nullptr,
        0);

    if (result != pdPASS)
    {
        Log.warningln("Failed to start SD card delta time task");
    }
}

bool SdCardService::isLogFileOpen() const
{
    return logFile.isOpen();
}
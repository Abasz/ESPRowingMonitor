#include <array>
#include <cstddef>
#include <fstream>
#include <span>
#include <string_view>

#include "./ArduinoLog.h"

#include "./globals.h"

#include "../../src/rower/flywheel.service.h"
#include "../../src/rower/stroke.controller.h"
#include "./test.array.h"

namespace
{
    constexpr unsigned char freeLoopCyclesPerImpulse = 10U;

    void loop(const unsigned long now)
    {
        flywheelService.processRotation(now);

        // Simulate free loop cycles so the cyclic error filter processes its points
        for (unsigned char i = 0U; i < freeLoopCyclesPerImpulse; ++i)
        {
            strokeController.update();
        }
        if (strokeController.getRevCount() != strokeController.getPreviousRevCount())
        {
            Log.infoln("distance: %f", strokeController.getDistance() / 100.0);
            Log.infoln("revCount: %u", strokeController.getRevCount());
            strokeController.setPreviousRevCount();
        }

        if (strokeController.getStrokeCount() > strokeController.getPreviousStrokeCount())
        {
            Log.infoln("driveDuration: %f", strokeController.getDriveDuration());
            Log.infoln("recoveryDuration: %f", strokeController.getRecoveryDuration());
            Log.infoln("dragFactor: %d", strokeController.getDragFactor());
            Log.infoln("power: %d", strokeController.getAvgStrokePower());
            strokeController.setPreviousStrokeCount();
        }
    }

    void runRecordedDeltaTimes()
    {
        unsigned long now = 0UL;
        for (const auto &deltaTime : testDeltaTimes)
        {
            now += deltaTime;
            loop(now);
        }
    }

    void runSimulation()
    {
        constexpr auto minTimeThreshold = 40'000UL;
        constexpr auto maxTimeThreshold = 45'000UL;
        constexpr auto timeThresholdStep = 1'000UL;
        constexpr std::size_t impulseCount = 20'000UL;

        unsigned long now = 0UL;
        unsigned long timeThreshold = maxTimeThreshold;
        bool isTimeThresholdRising = false;
        for (std::size_t i = 0UL; i < impulseCount; ++i)
        {
            now += timeThreshold;

            loop(now);

            if (isTimeThresholdRising)
            {
                timeThreshold += timeThresholdStep;
            }
            else
            {
                timeThreshold -= timeThresholdStep;
            }

            if (timeThreshold == minTimeThreshold)
            {
                isTimeThresholdRising = true;
            }

            if (timeThreshold == maxTimeThreshold)
            {
                isTimeThresholdRising = false;
            }
        }
    }

    void runExternalFile(const char *const path)
    {
        unsigned long now = 0UL;
        unsigned long deltaTime = 0UL;

        std::ifstream deltaTimeStream(path);
        Log.infoln("Running external file: %s", path);
        while (deltaTimeStream >> deltaTime)
        {
            now += deltaTime;
            loop(now);
        }
    }
}

int main(const int argc, const char *argv[])
{
    const auto args = std::span(argv, static_cast<std::size_t>(argc)).subspan(1);

    if (args.empty())
    {
        runRecordedDeltaTimes();

        return 0;
    }

    if (std::string_view(args.front()) == "simulate")
    {
        runSimulation();

        return 0;
    }

    runExternalFile(args.front());

    return 0;
}

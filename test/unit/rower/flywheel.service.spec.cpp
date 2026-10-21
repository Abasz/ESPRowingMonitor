// IWYU pragma: no_include <format>
// IWYU pragma: no_include <string>
#include <algorithm>
#include <array>
#include <functional>
#include <numbers>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "fakeit.hpp"

#include "../include/Arduino.h"

#include "../include/globals.h"

#include "../../../src/rower/flywheel.service.h"
#include "../../../src/rower/stroke.model.h"
#include "../../../src/utils/settings.model.h"

struct portMUX_TYPE;

using namespace fakeit;

const std::array<unsigned long, 4> deltaTimes = {
    RowerProfile::Defaults::rotationDebounceTimeMin + 2000,
    RowerProfile::Defaults::rotationDebounceTimeMin + 1000,
    RowerProfile::Defaults::rotationDebounceTimeMin + 500,
    RowerProfile::Defaults::rotationDebounceTimeMin + 100,
};

TEST_CASE("FlywheelService", "[rower]")
{
    mockGlobals.Reset();
    mockArduino.Reset();

    Fake(Method(mockGlobals, setupRotationCapture));
    Fake(Method(mockGlobals, attachRotationInterrupt));

    std::vector<portMUX_TYPE *> enteredLocks;
    std::vector<portMUX_TYPE *> exitedLocks;
    When(Method(mockArduino, vPortEnterCriticalSafe)).AlwaysDo([&enteredLocks](portMUX_TYPE *const mux)
                                                               { enteredLocks.push_back(mux); });
    When(Method(mockArduino, vPortExitCriticalSafe)).AlwaysDo([&exitedLocks](portMUX_TYPE *const mux)
                                                              { exitedLocks.push_back(mux); });

    SECTION("setup method should")
    {
        FlywheelService flywheelService;

        flywheelService.setup(RowerProfile::MachineSettings{}, RowerProfile::SensorSignalSettings{});

        SECTION("setup rotation capture")
        {
            Verify(Method(mockGlobals, setupRotationCapture)).Once();
        }

        SECTION("attach rotation interrupt after capture setup")
        {
            Verify(Method(mockGlobals, setupRotationCapture) + Method(mockGlobals, attachRotationInterrupt)).Once();
        }
    }

    SECTION("processRotation method")
    {
        SECTION("should indicate data change via hasDataChanged method on new measurement")
        {
            FlywheelService flywheelService;

            flywheelService.processRotation(RowerProfile::Defaults::rotationDebounceTimeMin + 1000);

            REQUIRE(flywheelService.hasDataChanged());
        }

        SECTION("should ignore deltaTimes below the debounce time")
        {
            FlywheelService flywheelService;

            flywheelService.processRotation(RowerProfile::Defaults::rotationDebounceTimeMin - 1000);

            REQUIRE(flywheelService.hasDataChanged() == false);
        }

        SECTION("should update data inside a critical section")
        {
            FlywheelService flywheelService;

            flywheelService.processRotation(RowerProfile::Defaults::rotationDebounceTimeMin + 1000);

            Verify(Method(mockArduino, vPortEnterCriticalSafe) + Method(mockArduino, vPortExitCriticalSafe)).Once();
            REQUIRE(enteredLocks.size() == 1);
            REQUIRE(exitedLocks == enteredLocks);
        }

        SECTION("should release the critical section when the impulse is debounced")
        {
            FlywheelService flywheelService;

            flywheelService.processRotation(RowerProfile::Defaults::rotationDebounceTimeMin - 1000);

            REQUIRE(enteredLocks.size() == 1);
            REQUIRE(exitedLocks == enteredLocks);
        }

        SECTION("should release the critical section when the impulse is filtered")
        {
            const auto dtLarge = RowerProfile::Defaults::rotationDebounceTimeMin + 100'000U;
            const auto dtSmall = RowerProfile::Defaults::rotationDebounceTimeMin + 1000;

            FlywheelService flywheelService;

            flywheelService.processRotation(dtLarge);
            flywheelService.processRotation(dtLarge + dtSmall);

            REQUIRE(flywheelService.getData().rawImpulseCount == 1);
            REQUIRE(enteredLocks.size() == 3);
            REQUIRE(exitedLocks == enteredLocks);
        }

        SECTION("should update data based on new valid measurement")
        {
            RowingDataModels::FlywheelData expected{
                .rawImpulseCount = static_cast<unsigned long>(deltaTimes.size()),
                .deltaTime = deltaTimes.back(),
                .totalTime = std::ranges::fold_left(deltaTimes, 0UL, std::plus{}),
                .totalAngularDisplacement = (2 * std::numbers::pi) / RowerProfile::Defaults::impulsesPerRevolution * static_cast<double>(deltaTimes.size()),
                .cleanImpulseTime = std::ranges::fold_left(deltaTimes, 0UL, std::plus{}),
                .rawImpulseTime = std::ranges::fold_left(deltaTimes, 0UL, std::plus{}),
            };

            FlywheelService flywheelService;

            auto now = 0UL;

            for (const auto &testCase : deltaTimes)
            {
                now += testCase;
                flywheelService.processRotation(now);
            }

            const auto result = flywheelService.getData();

            REQUIRE(result.rawImpulseCount == expected.rawImpulseCount);
            REQUIRE(result.deltaTime == expected.deltaTime);
            REQUIRE(result.totalTime == expected.totalTime);
            REQUIRE(result.totalAngularDisplacement == expected.totalAngularDisplacement);
            REQUIRE(result.cleanImpulseTime == expected.cleanImpulseTime);
            REQUIRE(result.rawImpulseTime == expected.rawImpulseTime);
        }

        SECTION("should reset data changed indicator after reading the new data")
        {
            FlywheelService flywheelService;

            flywheelService.processRotation(RowerProfile::Defaults::rotationDebounceTimeMin + 1000);

            REQUIRE(flywheelService.hasDataChanged());

            static_cast<void>(flywheelService.getData());

            REQUIRE(flywheelService.hasDataChanged() == false);
        }

        SECTION("debounce filter")
        {
            const auto dtLarge1 = RowerProfile::Defaults::rotationDebounceTimeMin + 100000;
            const auto dtLarge2 = RowerProfile::Defaults::rotationDebounceTimeMin + 95000;
            const auto dtMed1 = RowerProfile::Defaults::rotationDebounceTimeMin + 50000;
            const auto dtMed2 = RowerProfile::Defaults::rotationDebounceTimeMin + 52000;
            const auto dtMed3 = RowerProfile::Defaults::rotationDebounceTimeMin + 54000;
            const auto dtSmall = RowerProfile::Defaults::rotationDebounceTimeMin + 1000;

            SECTION("should accept first impulse")
            {
                FlywheelService flywheelService;

                flywheelService.processRotation(dtLarge1);

                REQUIRE(flywheelService.hasDataChanged());
                const auto result = flywheelService.getData();
                REQUIRE(result.rawImpulseCount == 1);
                REQUIRE(result.deltaTime == dtLarge1);
            }

            SECTION("should accept second impulse when delta difference is small enough")
            {
                FlywheelService flywheelService;

                auto currentTime = dtLarge1;
                flywheelService.processRotation(currentTime);
                // diff = |102000 - 107000| = 5000 <= 102000 ✓
                currentTime += dtLarge2;
                flywheelService.processRotation(currentTime);

                const auto result = flywheelService.getData();
                REQUIRE(result.rawImpulseCount == 2);
                REQUIRE(result.deltaTime == dtLarge2);
            }

            SECTION("should reject impulse when delta drops significantly")
            {
                FlywheelService flywheelService;

                auto currentTime = dtLarge1;
                flywheelService.processRotation(currentTime);

                // diff = |8000 - 107000| = 99000 > 8000 ✗
                currentTime += dtSmall;
                flywheelService.processRotation(currentTime);

                const auto result = flywheelService.getData();
                REQUIRE(result.rawImpulseCount == 1);
                REQUIRE(result.deltaTime == dtLarge1);
            }

            SECTION("should handle gradually changing deltas")
            {
                FlywheelService flywheelService;

                auto currentTime = dtMed1;
                flywheelService.processRotation(currentTime);

                // diff = |52000 - 50000| = 2000 <= 52000 ✓
                currentTime += dtMed2;
                flywheelService.processRotation(currentTime);
                // diff = |54000 - 52000| = 2000 <= 54000 ✓
                currentTime += dtMed3;
                flywheelService.processRotation(currentTime);

                const auto result = flywheelService.getData();
                REQUIRE(result.rawImpulseCount == 3);
                REQUIRE(result.deltaTime == dtMed3);
            }

            SECTION("should demonstrate filter rejection with big delta jump")
            {
                FlywheelService flywheelService;

                auto currentTime = dtLarge1;
                flywheelService.processRotation(currentTime);

                // diff = |102000 - 107000| = 5000 <= 102000 ✓
                currentTime += dtLarge2;
                flywheelService.processRotation(currentTime);

                const auto validResult = flywheelService.getData();
                REQUIRE(validResult.rawImpulseCount == 2);
                REQUIRE(validResult.deltaTime == dtLarge2);

                // diff = |8000 - 102000| = 94000 > 8000 ✗
                currentTime += dtSmall;
                flywheelService.processRotation(currentTime);

                const auto finalResult = flywheelService.getData();
                REQUIRE(finalResult.rawImpulseCount == 2);
                REQUIRE(finalResult.deltaTime == dtLarge2);
            }
        }
    }

    SECTION("getData method should")
    {
        SECTION("read data inside a critical section")
        {
            FlywheelService flywheelService;

            static_cast<void>(flywheelService.getData());

            Verify(Method(mockArduino, vPortEnterCriticalSafe) + Method(mockArduino, vPortExitCriticalSafe)).Once();
            REQUIRE(enteredLocks.size() == 1);
            REQUIRE(exitedLocks == enteredLocks);
        }

        SECTION("use the same lock as processRotation")
        {
            FlywheelService flywheelService;

            flywheelService.processRotation(RowerProfile::Defaults::rotationDebounceTimeMin + 1000);
            static_cast<void>(flywheelService.getData());

            REQUIRE(enteredLocks.size() == 2);
            REQUIRE(enteredLocks.front() == enteredLocks.back());
        }
    }
}

#include <cmath>
#include <cstddef>
#include <fstream>
#include <numbers>
#include <string>
#include <vector>

#include "catch2/catch_message.hpp"
#include "catch2/catch_test_macros.hpp"
#include "catch2/catch_tostring.hpp"
#include "catch2/matchers/catch_matchers.hpp"
#include "catch2/matchers/catch_matchers_floating_point.hpp"
#include "catch2/matchers/catch_matchers_range_equals.hpp"

#include "../../../src/rower/stroke.model.h"
#include "../../../src/rower/stroke.service.h"
#include "../../../src/utils/configuration.h"
#include "../../../src/utils/enums.h"
#include "../../../src/utils/macros.h"
#include "../../../src/utils/settings.model.h"

TEST_CASE("StrokeService")
{
    const auto angularDisplacementPerImpulse = (2 * std::numbers::pi) / 3;

    std::ifstream deltaTimesStream("test/unit/rower/test-data/stroke.service.spec.deltaTimes.txt");
    REQUIRE(deltaTimesStream.good());

    std::vector<unsigned long> deltaTimes;
    const auto arraySize = 1'764;
    deltaTimes.reserve(arraySize);

    unsigned long deltaTimeTemp = 0;
    while (deltaTimesStream >> deltaTimeTemp)
    {
        deltaTimes.push_back(deltaTimeTemp);
    }

    REQUIRE(!deltaTimes.empty());

#if ENABLE_RUNTIME_SETTINGS
    SECTION("setup method should")
    {
        SECTION("change stroke phase detection related settings")
        {
            auto rawImpulseCount = 0UL;
            auto totalTime = 0UL;
            Configurations::precision totalAngularDisplacement = 0.0;

            StrokeService strokeService;
            strokeService.setup(RowerProfile::MachineSettings{},
                                RowerProfile::SensorSignalSettings{},
                                RowerProfile::DragFactorSettings{},
                                RowerProfile::StrokePhaseDetectionSettings{
                                    .strokeDetectionType = StrokeDetectionType::Torque,
                                    .minimumPoweredTorque = 0.5F,
                                    .minimumDragTorque = 0.2F,
                                    .minimumRecoverySlope = -0.1F,
                                    .minimumRecoveryTime = 500'000,
                                    .minimumDriveTime = 200'000,
                                    .impulseDataArrayLength = 5,
                                    .driveHandleForcesMaxCapacity = 15,
                                });

            for (const auto &deltaTime : deltaTimes)
            {
                totalAngularDisplacement += angularDisplacementPerImpulse;
                totalTime += deltaTime;
                rawImpulseCount++;
                RowingDataModels::FlywheelData data{
                    .rawImpulseCount = rawImpulseCount,
                    .deltaTime = deltaTime,
                    .totalTime = totalTime,
                    .totalAngularDisplacement = totalAngularDisplacement,
                    .cleanImpulseTime = totalTime,
                    .rawImpulseTime = totalTime,
                };
                strokeService.processData(data);
            }

            const auto rowingMetrics = strokeService.getData();

            CHECK(rowingMetrics.strokeCount == 11);
            CHECK(rowingMetrics.lastStrokeTime == 26'217'932);
            CHECK_THAT(rowingMetrics.distance, Catch::Matchers::WithinRel(9'235.75429732687371143, 0.0000001));
            CHECK(rowingMetrics.lastRevTime == 33'241'257);
        }

        SECTION("change sensor signal related settings")
        {
            auto rawImpulseCount = 0UL;
            auto totalTime = 0UL;
            Configurations::precision totalAngularDisplacement = 0.0;

            StrokeService strokeService;
            strokeService.setup(RowerProfile::MachineSettings{},
                                RowerProfile::SensorSignalSettings{
                                    .rotationDebounceTimeMin = RowerProfile::Defaults::rotationDebounceTimeMin,
                                    .rowingStoppedThresholdPeriod = 10'000'000,
                                },
                                RowerProfile::DragFactorSettings{},
                                RowerProfile::StrokePhaseDetectionSettings{});

            for (const auto &deltaTime : deltaTimes)
            {
                totalAngularDisplacement += angularDisplacementPerImpulse;
                totalTime += deltaTime;
                rawImpulseCount++;
                RowingDataModels::FlywheelData data{
                    .rawImpulseCount = rawImpulseCount,
                    .deltaTime = deltaTime,
                    .totalTime = totalTime,
                    .totalAngularDisplacement = totalAngularDisplacement,
                    .cleanImpulseTime = totalTime,
                    .rawImpulseTime = totalTime,
                };
                strokeService.processData(data);
            }

            const auto rowingMetrics = strokeService.getData();

            REQUIRE(rowingMetrics.strokeCount == 10);
            REQUIRE(rowingMetrics.lastStrokeTime == 26'678'792);
            const auto expectedDistance = 9'718.60412521780199313;
            REQUIRE_THAT(rowingMetrics.distance, Catch::Matchers::WithinRel(expectedDistance, 0.0000001));
            REQUIRE(rowingMetrics.lastRevTime == 36'691'429);
        }

        SECTION("change drag factor related settings")
        {
            auto rawImpulseCount = 0UL;
            auto totalTime = 0UL;
            Configurations::precision totalAngularDisplacement = 0.0;

            StrokeService strokeService;
            strokeService.setup(RowerProfile::MachineSettings{},
                                RowerProfile::SensorSignalSettings{},
                                RowerProfile::DragFactorSettings{
                                    .goodnessOfFitThreshold = 0.1,
                                    .maxDragFactorRecoveryPeriod = 2'000'000,
                                    .lowerDragFactorThreshold = 0.0,
                                    .upperDragFactorThreshold = 1.0,
                                    .dragCoefficientsArrayLength = 10,
                                },
                                RowerProfile::StrokePhaseDetectionSettings{});

            for (const auto &deltaTime : deltaTimes)
            {
                totalAngularDisplacement += angularDisplacementPerImpulse;
                totalTime += deltaTime;
                rawImpulseCount++;
                RowingDataModels::FlywheelData data{
                    .rawImpulseCount = rawImpulseCount,
                    .deltaTime = deltaTime,
                    .totalTime = totalTime,
                    .totalAngularDisplacement = totalAngularDisplacement,
                    .cleanImpulseTime = totalTime,
                    .rawImpulseTime = totalTime,
                };
                strokeService.processData(data);
            }

            const auto rowingMetrics = strokeService.getData();

            REQUIRE(rowingMetrics.strokeCount == 10);
            REQUIRE(rowingMetrics.lastStrokeTime == 26'700'351);
            REQUIRE_THAT(rowingMetrics.distance, Catch::Matchers::WithinRel(9'303.56648751914144668, 0.0000001));
            REQUIRE(rowingMetrics.lastRevTime == 33'706'297);
        }

        SECTION("change machine related settings")
        {
            auto rawImpulseCount = 0UL;
            auto totalTime = 0UL;
            Configurations::precision totalAngularDisplacement = 0.0;

            const auto impulsesPerRevolution = 4;

            StrokeService strokeService;
            strokeService.setup(RowerProfile::MachineSettings{
                                    .impulsesPerRevolution = impulsesPerRevolution,
                                    .flywheelInertia = 0.06F,
                                    .concept2MagicNumber = 2.9F,
                                    .sprocketRadius = 0.02F,
                                },
                                RowerProfile::SensorSignalSettings{}, RowerProfile::DragFactorSettings{}, RowerProfile::StrokePhaseDetectionSettings{});

            const auto angularDisplacementMachineSettings = (2 * std::numbers::pi) / impulsesPerRevolution;

            for (const auto &deltaTime : deltaTimes)
            {
                totalAngularDisplacement += angularDisplacementMachineSettings;
                totalTime += deltaTime;
                rawImpulseCount++;
                RowingDataModels::FlywheelData data{
                    .rawImpulseCount = rawImpulseCount,
                    .deltaTime = deltaTime,
                    .totalTime = totalTime,
                    .totalAngularDisplacement = totalAngularDisplacement,
                    .cleanImpulseTime = totalTime,
                    .rawImpulseTime = totalTime,
                };
                strokeService.processData(data);
            }

            const auto rowingMetrics = strokeService.getData();

            REQUIRE(rowingMetrics.strokeCount == 10);
            REQUIRE(rowingMetrics.lastStrokeTime == 26'678'792);
            REQUIRE_THAT(rowingMetrics.distance, Catch::Matchers::WithinRel(7'088.57396565496583207, 0.0000001));
            REQUIRE(rowingMetrics.lastRevTime == 33'706'297);
        }
    }
#endif

    SECTION("should have correct settings for test")
    {
        CHECK(RowerProfile::Defaults::impulsesPerRevolution == 3);
        CHECK(RowerProfile::Defaults::impulseDataArrayLength == 7);
        CHECK_THAT(RowerProfile::Defaults::flywheelInertia, Catch::Matchers::WithinRel(0.073F, 0.000001F));
        CHECK(RowerProfile::Defaults::dragCoefficientsArrayLength == 1);
        CHECK_THAT(RowerProfile::Defaults::goodnessOfFitThreshold, Catch::Matchers::WithinRel(0.97F, 0.000001F));
        CHECK(RowerProfile::Defaults::rotationDebounceTimeMin == 7'000);
        CHECK_THAT(RowerProfile::Defaults::sprocketRadius, Catch::Matchers::WithinRel(1.5F / 100, 0.000001F));
        CHECK(RowerProfile::Defaults::minimumDriveTime == 400'000);
        CHECK(RowerProfile::Defaults::minimumRecoveryTime == 800'000);
    }

    std::ifstream slopeStream("test/unit/rower/test-data/stroke.service.spec.slope.txt");
    REQUIRE(slopeStream.good());

    std::ifstream torqueStream("test/unit/rower/test-data/stroke.service.spec.torque.txt");
    REQUIRE(torqueStream.good());

    std::ifstream forceCurveStream("test/unit/rower/test-data/stroke.service.spec.forceCurves.txt");
    REQUIRE(forceCurveStream.good());

    std::ifstream dragFactorStream("test/unit/rower/test-data/stroke.service.spec.dragFactor.txt");
    REQUIRE(dragFactorStream.good());

    std::vector<double> slopes;
    slopes.reserve(arraySize - 1);
    std::vector<double> torques;
    torques.reserve(arraySize - 1);
    std::vector<std::vector<float>> forceCurves;
    forceCurves.reserve(10);
    std::vector<double> dragFactors;
    dragFactors.reserve(10);

    auto slope = 0.0;
    while (slopeStream >> slope)
    {
        slopes.push_back(slope);
    }

    auto torque = 0.0;
    while (torqueStream >> torque)
    {
        torques.push_back(torque);
    }

    auto dragFactor = 0.0;
    while (dragFactorStream >> dragFactor)
    {
        dragFactors.push_back(dragFactor);
    }

    std::string forceCurve;
    while (forceCurveStream >> forceCurve)
    {
        std::size_t pos_start = 0;
        std::size_t pos_end = 0;
        std::string token;
        std::vector<float> res;

        while ((pos_end = forceCurve.find(',', pos_start)) != std::string::npos)
        {
            token = forceCurve.substr(pos_start, pos_end - pos_start);
            pos_start = pos_end + 1;
            res.push_back(std::stof(token));
        }

        res.push_back(std::stof(forceCurve.substr(pos_start)));

        forceCurves.push_back(res);
    }

    REQUIRE(!slopes.empty());
    REQUIRE(!torques.empty());
    REQUIRE(!forceCurves.empty());

    SECTION("processData method should correctly determine")
    {
        StrokeService strokeService;
        auto rawImpulseCount = 0UL;
        auto totalTime = 0UL;
        Configurations::precision totalAngularDisplacement = 0.0;
        RowingDataModels::RowingMetrics rowingMetrics;
        for (const auto &deltaTime : deltaTimes)
        {
            totalAngularDisplacement += angularDisplacementPerImpulse;
            totalTime += deltaTime;
            rawImpulseCount++;
            RowingDataModels::FlywheelData data{
                .rawImpulseCount = rawImpulseCount,
                .deltaTime = deltaTime,
                .totalTime = totalTime,
                .totalAngularDisplacement = totalAngularDisplacement,
                .cleanImpulseTime = totalTime,
                .rawImpulseTime = totalTime,
            };

            // Simulate free loop cycle and process 10 points for cyclic error filter
            for (int i = 0; i < 10; ++i)
            {
                strokeService.processFilterBuffer();
            }
            strokeService.processData(data);
            const auto prevStrokeCount = rowingMetrics.strokeCount;
            rowingMetrics = strokeService.getData();

            if (rowingMetrics.strokeCount > prevStrokeCount)
            {
                SECTION("force curves on new stroke (" + std::to_string(rowingMetrics.strokeCount) + ")")
                {
                    INFO("deltaTime: " << deltaTime << ", stroke number: " << rowingMetrics.strokeCount);
                    CHECK_THAT(rowingMetrics.driveHandleForces, Catch::Matchers::RangeEquals(forceCurves.at(rowingMetrics.strokeCount - 1), [](float first, float second)
                                                                                             { return std::abs(first - second) < 0.00001F; }));
                    CHECK_THAT(rowingMetrics.dragCoefficient * 1e6, Catch::Matchers::WithinRel(dragFactors.at(rowingMetrics.strokeCount - 1), 0.0000001));
                }
            }
        }

        SECTION("total rowing metrics")
        {
            REQUIRE(rowingMetrics.strokeCount == 10);
            REQUIRE(rowingMetrics.lastStrokeTime == 26'896'514);
            const auto expectedDistance = 9'311.04870335398663883;
            REQUIRE_THAT(rowingMetrics.distance, Catch::Matchers::WithinRel(expectedDistance, 0.0000001));
            REQUIRE(rowingMetrics.lastRevTime == 33'925'253);
        }
    }
}

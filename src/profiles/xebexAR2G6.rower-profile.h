#pragma once

#include "../utils/macros.h"

// NOLINTBEGIN(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)

// Xebex Air Rower 2.0 — AR-2-G6 console
// Tuned vs stock console (SPM / watts / pace) on Waveshare ESP32-S3-Zero.
// Sensor: console CN9 Brown/Black → GPIO1 (board profile), digital INPUT_PULLUP.

#define DEVICE_NAME XebexAir
// clang-format off
// NOLINTNEXTLINE(bugprone-macro-parentheses)
#define MODEL_NUMBER AR-2-G6
// clang-format on
#define SERIAL_NUMBER "xebex-ar2g6"

// Machine settings
#define IMPULSES_PER_REVOLUTION 6
#define FLYWHEEL_INERTIA 0.09844
#define SPROCKET_RADIUS 1.50
#define CONCEPT_2_MAGIC_NUMBER 2.8

// Sensor signal filter settings
#define ROTATION_DEBOUNCE_TIME_MIN 5
#define ROWING_STOPPED_THRESHOLD_PERIOD 7'000

// Drag factor filter settings
#define GOODNESS_OF_FIT_THRESHOLD 0.90
#define MAX_DRAG_FACTOR_RECOVERY_PERIOD 5'000
#define LOWER_DRAG_FACTOR_THRESHOLD 75
#define UPPER_DRAG_FACTOR_THRESHOLD 250
#define DRAG_COEFFICIENTS_ARRAY_LENGTH 1

// Stroke phase detection filter settings
#define MINIMUM_POWERED_TORQUE 0
#define MINIMUM_DRAG_TORQUE 0.05
#define STROKE_DETECTION_TYPE STROKE_DETECTION_TORQUE
#define MINIMUM_RECOVERY_SLOPE 0.01
#define MINIMUM_RECOVERY_TIME 800
#define MINIMUM_DRIVE_TIME 400
#define IMPULSE_DATA_ARRAY_LENGTH 11
#define DRIVE_HANDLE_FORCES_MAX_CAPACITY 110
// #define FLOATING_POINT_PRECISION PRECISION_DOUBLE

// NOLINTEND(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)

#pragma once

#include "../utils/macros.h"

// NOLINTBEGIN(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)
#define DEVICE_NAME MerachNovaRow
#define MODEL_NUMBER R50

// Machine settings
#define IMPULSES_PER_REVOLUTION 4
#define FLYWHEEL_INERTIA 0.105
#define SPROCKET_RADIUS 1.43
#define CONCEPT_2_MAGIC_NUMBER 2.8

// Sensor signal filter settings
#define ROTATION_DEBOUNCE_TIME_MIN 6
#define ROWING_STOPPED_THRESHOLD_PERIOD 6'000

// Drag factor filter settings
#define GOODNESS_OF_FIT_THRESHOLD 0.90
#define MAX_DRAG_FACTOR_RECOVERY_PERIOD 6'000
#define LOWER_DRAG_FACTOR_THRESHOLD 75
#define UPPER_DRAG_FACTOR_THRESHOLD 250
#define DRAG_COEFFICIENTS_ARRAY_LENGTH 1

// Stroke phase detection filter settings
#define MINIMUM_POWERED_TORQUE 0
#define MINIMUM_DRAG_TORQUE 0.08
#define STROKE_DETECTION_TYPE STROKE_DETECTION_TORQUE
#define MINIMUM_RECOVERY_SLOPE 0 // Only relevant if STROKE_DETECTION_TYPE is either BOTH or SLOPE
#define MINIMUM_RECOVERY_TIME 600
#define MINIMUM_DRIVE_TIME 300
#define IMPULSE_DATA_ARRAY_LENGTH 7
#define DRIVE_HANDLE_FORCES_MAX_CAPACITY 70
// #define FLOATING_POINT_PRECISION PRECISION_DOUBLE

// NOLINTEND(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)
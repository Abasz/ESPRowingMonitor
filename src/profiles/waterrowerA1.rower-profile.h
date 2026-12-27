#pragma once

#include "../utils/macros.h"

// NOLINTBEGIN(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)
// Starting profile for WaterRower A1 (Hybrid Monorail) with 6-magnet clutch ring.
// Runtime settings stay enabled so inertia, drag bounds, debounce, and magic number
// can be tuned live via the WebGUI without reflashing.
// See docs/waterrower-a1/README.md for calibration notes and decisions.
#define ENABLE_RUNTIME_SETTINGS true

#define DEVICE_NAME WaterRower A1
#define MODEL_NUMBER A1 Hybrid
#define ADD_BLE_SERVICE_TO_DEVICE_NAME false

// Machine settings
#define IMPULSES_PER_REVOLUTION 6
#define FLYWHEEL_INERTIA 0.5      // Starting estimate for water flywheel (kg*m^2); calibrate on machine
#define SPROCKET_RADIUS 3.0       // Placeholder in cm (converted to meters in settings.model.h); measure on machine
#define CONCEPT_2_MAGIC_NUMBER 2.8

// Sensor signal filter settings
// 4500 / 5 = 900 (< 1000 warning limit in src/utils/macros.h)
#define ROTATION_DEBOUNCE_TIME_MIN 5
#define ROWING_STOPPED_THRESHOLD_PERIOD 7'000

// Drag factor filter settings (wide initial bounds for water resistance; tighten after logging real strokes)
#define GOODNESS_OF_FIT_THRESHOLD 0.90
#define MAX_DRAG_FACTOR_RECOVERY_PERIOD 4'500
#define LOWER_DRAG_FACTOR_THRESHOLD 50
#define UPPER_DRAG_FACTOR_THRESHOLD 50'000
#define DRAG_COEFFICIENTS_ARRAY_LENGTH 3

// Stroke phase detection filter settings
#define MINIMUM_POWERED_TORQUE 0
#define MINIMUM_DRAG_TORQUE 0
#define STROKE_DETECTION_TYPE STROKE_DETECTION_SLOPE
#define MINIMUM_RECOVERY_SLOPE 0
#define MINIMUM_RECOVERY_TIME 400
#define MINIMUM_DRIVE_TIME 350
#define IMPULSE_DATA_ARRAY_LENGTH 6
#define DRIVE_HANDLE_FORCES_MAX_CAPACITY 120

// NOLINTEND(cppcoreguidelines-macro-usage,cppcoreguidelines-macro-to-enum)

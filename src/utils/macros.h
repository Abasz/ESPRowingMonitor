#pragma once

#include <array>
#include <limits>
#include <string_view>
#include <utility>

#include "soc/gpio_num.h"
#include "soc/soc_caps.h"

#if defined(UNIT_TEST)
    #include "../../test/unit/include/test.settings.h"
#elif USE_CUSTOM_SETTINGS == true
    #include "../custom.settings.h"
#else
    #include "../default.settings.h"
#endif
#include "./enums.h"

// NOLINTBEGIN(cppcoreguidelines-macro-usage)
consteval std::string_view getCompileMonth()
{
    constexpr auto month = std::string_view(__DATE__).substr(0, 3);

    constexpr std::array<std::pair<std::string_view, std::string_view>, 12> monthMap = {{{"Jan", "01"}, {"Feb", "02"}, {"Mar", "03"}, {"Apr", "04"}, {"May", "05"}, {"Jun", "06"}, {"Jul", "07"}, {"Aug", "08"}, {"Sep", "09"}, {"Oct", "10"}, {"Nov", "11"}, {"Dec", "12"}}};

    for (const auto &[key, value] : monthMap)
    {
        if (month == key)
        {
            return value;
        }
    }

    std::unreachable();
}

consteval std::array<char, 8> getCompileDate()
{
    constexpr auto day = std::string_view(__DATE__).substr(4, 2);
    constexpr auto month = getCompileMonth();
    constexpr auto year = std::string_view(__DATE__).substr(7, 4);

    const char zeroChar = 48;
    const char spaceChar = 32;

    return {
        year.at(0),
        year.at(1),
        year.at(2),
        year.at(3),
        month.at(0),
        month.at(1),
        day.at(0) == spaceChar ? zeroChar : day.at(0),
        day.at(1),
    };
}

consteval std::string_view extractClassName(const std::string_view className)
{
    auto end = className.find("::");
    if (end == std::string_view::npos)
    {
        return {"UnknownClass"};
    }

    const auto start = className.rfind(' ', end) + 1;

    return className.substr(start, end - start);
}

consteval std::string_view getHardwareRevision()
{
#if defined(HARDWARE_REVISION)
    return {HARDWARE_REVISION};
#elif defined(BOARD_PROFILE)
    constexpr auto profile = std::string_view(BOARD_PROFILE);

    std::string_view profileSearchTerm = "profiles/";
    auto filenameStart = profile.find(profileSearchTerm);
    if (filenameStart == std::string_view::npos)
    {
        return {"Custom"};
    }

    filenameStart += profileSearchTerm.size();

    auto filename = profile.substr(filenameStart);

    std::string_view boardSearchTerm = ".board-profile.h";
    auto end = filename.find(boardSearchTerm);
    if (end == std::string_view::npos)
    {
        return {"Custom"};
    }

    return filename.substr(0, end);
#else
    return {"Custom"};
#endif
}

#define PRECISION_FLOAT 0
#define PRECISION_DOUBLE 1
#define STROKE_DETECTION_TORQUE 0
#define STROKE_DETECTION_SLOPE 1
#define STROKE_DETECTION_BOTH 2

#define CONCAT2(A, B) A##B
#define CONCAT2_DEFERRED(A, B) CONCAT2(A, B)
#define IF_0(true_case, false_case) false_case
#define IF_1(true_case, false_case) true_case
#define IF(condition, true_case, false_case) CONCAT2_DEFERRED(IF_, condition)(true_case, false_case)
#define VAL(str) #str
#define TOSTRING(str) VAL(str)
#define EMPTY(...) (true __VA_OPT__(&&false))
// NOLINTNEXTLINE(bugprone-reserved-identifier)
#define __CLASS_NAME__ extractClassName(__PRETTY_FUNCTION__)

#if defined(SOC_RMT_SUPPORT_DMA)
    #define RMT_DMA_SUPPORTED true
#else
    #define RMT_DMA_SUPPORTED false
#endif

#if !defined(ENABLE_RUNTIME_SETTINGS)
    #define ENABLE_RUNTIME_SETTINGS false
#endif

#if !defined(ENABLE_DEBOUNCE_FILTER)
    #define ENABLE_DEBOUNCE_FILTER false
#endif

#if !defined(DEFAULT_CPS_LOGGING_LEVEL)
    #define DEFAULT_CPS_LOGGING_LEVEL ArduinoLogLevel::LogLevelTrace
#endif

#if !defined(DEFAULT_BLE_SERVICE)
    #define DEFAULT_BLE_SERVICE BleServiceFlag::CpsService
#endif

#if !defined(MIN_BLE_UPDATE_INTERVAL)
    #define MIN_BLE_UPDATE_INTERVAL 4'000
#endif

#if MIN_BLE_UPDATE_INTERVAL < 1'000
    #error "MIN_BLE_UPDATE_INTERVAL is set to less than 1,000 milliseconds which is not allowed"
#endif

#if STROKE_DETECTION_TYPE == STROKE_DETECTION_BOTH
    #define STROKE_DETECTION StrokeDetectionType::Both
#elif STROKE_DETECTION_TYPE == STROKE_DETECTION_SLOPE
    #define STROKE_DETECTION StrokeDetectionType::Slope
#else
    #define STROKE_DETECTION StrokeDetectionType::Torque
#endif

#if !defined(LED_PIN)
    // RGB_BUILTIN is a virtual rgbLedWrite() pin offset by SOC_GPIO_PIN_COUNT on most boards and the GPIO itself on a few, so derive the GPIO from it
    #if defined(RGB_BUILTIN)
        #define LED_PIN ((RGB_BUILTIN) >= SOC_GPIO_PIN_COUNT ? (RGB_BUILTIN) - SOC_GPIO_PIN_COUNT : (RGB_BUILTIN))
        #if !defined(IS_RGB)
            #define IS_RGB true
        #endif
    #elif defined(LED_BUILTIN)
        #define LED_PIN LED_BUILTIN
    #else
        #define LED_PIN GPIO_NUM_NC
    #endif
#endif

#if !defined(IS_RGB)
    #define IS_RGB false
#endif

#if !defined(RGB_LED_COLOR_CHANNEL_ORDER)
    #define RGB_LED_COLOR_CHANNEL_ORDER EOrder::RGB
#endif

#if !defined(BATTERY_PIN_NUMBER)
    #define BATTERY_PIN_NUMBER GPIO_NUM_NC
#endif

#if !defined(BAUD_RATE)
    #define BAUD_RATE BaudRates::Baud115200
#endif

#if !defined(DEVICE_NAME)
    #define DEVICE_NAME ESPRM
#endif

#if !defined(SERIAL_NUMBER)
    #define SERIAL_NUMBER ""
#endif

#if !defined(ADD_BLE_SERVICE_TO_DEVICE_NAME)
    #define ADD_BLE_SERVICE_TO_DEVICE_NAME true
#endif

#if !defined(ADD_SERIAL_TO_DEVICE_NAME)
    #define ADD_SERIAL_TO_DEVICE_NAME false
#endif

#if !defined(SENSOR_ON_SWITCH_PIN_NUMBER)
    #define SENSOR_ON_SWITCH_PIN_NUMBER GPIO_NUM_NC
#endif

#if !defined(SD_CARD_CHIP_SELECT_PIN)
    #define SD_CARD_CHIP_SELECT_PIN GPIO_NUM_NC
#endif

#if !defined(WAKEUP_SENSOR_PIN_NUMBER)
    #define WAKEUP_SENSOR_PIN_NUMBER GPIO_NUM_NC
#endif

#if !defined(LOG_CALIBRATION)
    #define LOG_CALIBRATION false
#endif

#if !defined(HAS_BLE_EXTENDED_METRICS)
    #define HAS_BLE_EXTENDED_METRICS true
#endif
#if !defined(BLE_SIGNAL_STRENGTH)
    #define BLE_SIGNAL_STRENGTH BleSignalStrength::MaxPower
#endif

#if !defined(ENABLE_BLUETOOTH_DELTA_TIME_LOGGING)
    #define ENABLE_BLUETOOTH_DELTA_TIME_LOGGING false
#endif

#if !defined(SUPPORT_SD_CARD_LOGGING)
    #define SUPPORT_SD_CARD_LOGGING false
#endif

#if !defined(DRIVE_HANDLE_FORCES_MAX_CAPACITY)
    #define DRIVE_HANDLE_FORCES_MAX_CAPACITY UCHAR_MAX
#endif

#if !defined(CYCLIC_ERROR_AGGRESSIVENESS)
    #define CYCLIC_ERROR_AGGRESSIVENESS 1
#endif

// NOLINTBEGIN(cppcoreguidelines-macro-to-enum)
#define MAX_IMPULSES_PER_REVOLUTION 12
// NOLINTEND(cppcoreguidelines-macro-to-enum)

// Sanity checks and validations
#if !SOC_MCPWM_SUPPORTED || SOC_MCPWM_CAPTURE_CLK_FROM_GROUP || !SOC_PM_SUPPORT_EXT0_WAKEUP
    #error "Unsupported chip: ESP Rowing Monitor runs only on the ESP32 and the ESP32-S3, because impulse timing needs an MCPWM capture unit clocked from the APB clock and deep sleep needs EXT0 wakeup. Please see docs/installation.md#supported-chips for further information"
#endif

static_assert(SUPPORT_SD_CARD_LOGGING == false || (SUPPORT_SD_CARD_LOGGING == true && SD_CARD_CHIP_SELECT_PIN != GPIO_NUM_NC), "SD Card chip select pin is not provided. Please define 'SD_CARD_CHIP_SELECT_PIN' with the GPIO to which chip select is connected");

static_assert(ROTATION_DEBOUNCE_TIME_MIN > 0, "ROTATION_DEBOUNCE_TIME_MIN should be at least 1 millisecond");
static_assert(ROTATION_DEBOUNCE_TIME_MIN * 1'000ULL <= std::numeric_limits<unsigned short>::max(), "ROTATION_DEBOUNCE_TIME_MIN should not exceed 65 milliseconds, as it is stored in microseconds in an unsigned short");

static_assert(IMPULSES_PER_REVOLUTION > 0, "IMPULSES_PER_REVOLUTION should be at least 1");
static_assert(IMPULSES_PER_REVOLUTION <= MAX_IMPULSES_PER_REVOLUTION, "IMPULSES_PER_REVOLUTION should not exceed " TOSTRING(MAX_IMPULSES_PER_REVOLUTION));
static_assert(DRAG_COEFFICIENTS_ARRAY_LENGTH > 0, "DRAG_COEFFICIENTS_ARRAY_LENGTH should be at least 1");
static_assert(DRAG_COEFFICIENTS_ARRAY_LENGTH <= std::numeric_limits<unsigned char>::max(), "DRAG_COEFFICIENTS_ARRAY_LENGTH should not exceed 255, as it is stored in an unsigned char");
static_assert(VOLTAGE_DIVIDER_RATIO >= 1, "VOLTAGE_DIVIDER_RATIO should be at least 1");
static_assert(BATTERY_LEVEL_ARRAY_LENGTH > 0, "BATTERY_LEVEL_ARRAY_LENGTH should be at least 1");
static_assert(BATTERY_LEVEL_ARRAY_LENGTH <= std::numeric_limits<unsigned char>::max(), "BATTERY_LEVEL_ARRAY_LENGTH should not exceed 255, as it is stored in an unsigned char");
static_assert(INITIAL_BATTERY_LEVEL_MEASUREMENT_COUNT > 0, "INITIAL_BATTERY_LEVEL_MEASUREMENT_COUNT should be at least 1");
static_assert(INITIAL_BATTERY_LEVEL_MEASUREMENT_COUNT <= std::numeric_limits<unsigned char>::max(), "INITIAL_BATTERY_LEVEL_MEASUREMENT_COUNT should not exceed 255, as it is stored in an unsigned char");

#if ROTATION_DEBOUNCE_TIME_MIN > 0
    #if (MAX_DRAG_FACTOR_RECOVERY_PERIOD) / (ROTATION_DEBOUNCE_TIME_MIN) > 1'250
        #error "Theoretically the recovery may end up creating a vector with a max of 1250 data points (which amount in reality would depend on, among others, the drag) that would use up too much memory and crash the application. Please reduce the MAX_DRAG_FACTOR_RECOVERY_PERIOD property to avoid this. Please see docs for further information"
    #elif (MAX_DRAG_FACTOR_RECOVERY_PERIOD) / (ROTATION_DEBOUNCE_TIME_MIN) > 1'000
        #warning "Theoretically the recovery may end up creating a vector with a max of 1000 data points (which amount reality would depend on, among others, the drag). This vector size would use up a considerable amount of memory and can cause instability and crash. Please consider reducing the MAX_DRAG_FACTOR_RECOVERY_PERIOD property to avoid this. Please see docs for further information"
    #endif
#endif

// NOLINTBEGIN(cppcoreguidelines-macro-to-enum)
#define maxImpulseWhenDouble 16
#define maxImpulseWhenFloat 18
// NOLINTEND(cppcoreguidelines-macro-to-enum)

#if defined(FLOATING_POINT_PRECISION) && FLOATING_POINT_PRECISION != PRECISION_DOUBLE && FLOATING_POINT_PRECISION != PRECISION_FLOAT
    #error "Invalid floating point precision setting"
#endif
#if IMPULSE_DATA_ARRAY_LENGTH < 3
    #error "IMPULSE_DATA_ARRAY_LENGTH should be more than 2"
#endif
#if IMPULSE_DATA_ARRAY_LENGTH > maxImpulseWhenFloat
    #error "Using too many data points will increase loop execution time. It should be less than 19"
#endif

#if IMPULSE_DATA_ARRAY_LENGTH <= (maxImpulseWhenDouble - 2)
    #if !defined(FLOATING_POINT_PRECISION)
        #define PRECISION double
    #else
        #define PRECISION IF(FLOATING_POINT_PRECISION, double, float)
    #endif
#endif
#if IMPULSE_DATA_ARRAY_LENGTH >= (maxImpulseWhenDouble - 1) && IMPULSE_DATA_ARRAY_LENGTH <= maxImpulseWhenDouble
    #if !defined(FLOATING_POINT_PRECISION)
        #define PRECISION float
    #elif defined(FLOATING_POINT_PRECISION)
        #if FLOATING_POINT_PRECISION == PRECISION_DOUBLE
            #warning "Using too many data points (i.e. setting `IMPULSE_DATA_ARRAY_LENGTH` to a high number) will increase loop execution time. Using 16 and a precision of double would require around 2.6-3.3ms to complete all calculations. Hence impulses may be missed. So setting precision to float to save on execution time (but potentially loose some precision). Thus, consider changing precision from double to float. For further details please refer to [docs](docs/settings.md#impulse_data_array_length)"
        #endif
        #define PRECISION IF(FLOATING_POINT_PRECISION, double, float)
    #endif
#endif
#if IMPULSE_DATA_ARRAY_LENGTH > maxImpulseWhenDouble && IMPULSE_DATA_ARRAY_LENGTH < maxImpulseWhenFloat
    #if (FLOATING_POINT_PRECISION == PRECISION_DOUBLE)
        #warning "Using too many data points (i.e. setting `IMPULSE_DATA_ARRAY_LENGTH` to a high number) will increase loop execution time. Using 17 and a precision of double would require 2.8-3.5ms to complete all calculation. Hence impulses may be missed. So setting precision to float to save on execution time (but potentially loose some precision). For further details please refer to [docs](docs/settings.md#impulse_data_array_length)"
    #endif
    #define PRECISION float
#endif
// NOLINTEND(cppcoreguidelines-macro-usage)
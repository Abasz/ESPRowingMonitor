#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma once

#include <cstddef>
#include <functional>

#include "fakeit.hpp"

// NOLINTNEXTLINE(cppcoreguidelines-use-enum-class)
enum gpio_num_t : char;

using BaseType_t = int;
using UBaseType_t = unsigned int;
using TaskFunction_t = void (*)(void *);
using TaskHandle_t = void *;
using voidFuncPtr = void (*)();

inline constexpr BaseType_t pdPASS = 1;

struct hw_timer_t;
struct portMUX_TYPE;
// NOLINTNEXTLINE(cppcoreguidelines-use-enum-class)
enum esp_mac_type_t : unsigned char;

inline constexpr int FALLING = 0x02;
inline constexpr int INPUT = 0x01;
inline constexpr int OUTPUT = 0x03;
inline constexpr int INPUT_PULLUP = 0x05;
inline constexpr int LOW = 0x00;
inline constexpr int HIGH = 0x01;
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage,modernize-use-std-numbers)
#define PI 3.1415926535897932384626433832795
#define LED_BUILTIN GPIO_NUM_2
#define IRAM_ATTR

class Print
{
private:
public:
    Print() = default;

    // NOLINTNEXTLINE(readability-convert-member-functions-to-static)
    std::size_t print([[maybe_unused]] const char *const text)
    {
        return 0;
    };
};

class MockArduino
{
protected:
    ~MockArduino() = default;

public:
    virtual void abort(int errorCode) = 0;
    virtual unsigned long analogReadMilliVolts(unsigned char pin) = 0;
    virtual void pinMode(unsigned char pin, unsigned char mode) = 0;
    virtual void digitalWrite(unsigned char pin, unsigned char val) = 0;
    virtual unsigned long micros() = 0;
    virtual unsigned long millis() = 0;
    virtual int digitalRead(unsigned char pin) = 0;
    virtual void gpio_hold_en(gpio_num_t gpio_num) = 0;
    virtual void gpio_deep_sleep_hold_en() = 0;
    virtual int gpio_pullup_en(gpio_num_t gpio_num) = 0;
    virtual int rtc_gpio_pullup_en(gpio_num_t gpio_num) = 0;
    virtual unsigned short analogRead(unsigned char pin) = 0;
    virtual void delay(unsigned int delay) = 0;
    virtual unsigned int esp_sleep_get_wakeup_causes() = 0;
    virtual void esp_sleep_enable_ext0_wakeup(gpio_num_t gpio_num, int level) = 0;
    virtual void esp_deep_sleep_start() = 0;
    virtual BaseType_t xTaskCreatePinnedToCore(TaskFunction_t pvTaskCode,
                                               const char *pcName,
                                               unsigned int usStackDepth,
                                               void *pvParameters,
                                               UBaseType_t uxPriority,
                                               TaskHandle_t *pvCreatedTask,
                                               BaseType_t xCoreID) = 0;
    virtual void vTaskDelete(TaskHandle_t xTaskToDelete) = 0;
    virtual void vPortEnterCriticalSafe(portMUX_TYPE *mux) = 0;
    virtual void vPortExitCriticalSafe(portMUX_TYPE *mux) = 0;
    virtual int esp_read_mac(unsigned char *mac, esp_mac_type_t type) = 0;
};

extern fakeit::Mock<MockArduino> mockArduino;

inline unsigned char digitalPinToInterrupt(gpio_num_t pin)
{
    return static_cast<unsigned char>(pin);
}
inline void attachInterrupt(unsigned char pin, const std::function<void(void)> &intRoutine, int mode) {}
inline void detachInterrupt(unsigned char pin) {};

inline unsigned long analogReadMilliVolts(unsigned char pin)
{
    return mockArduino.get().analogReadMilliVolts(pin);
};
inline void pinMode(unsigned char pin, unsigned char mode)
{
    mockArduino.get().pinMode(pin, mode);
}
inline void digitalWrite(unsigned char pin, unsigned char val)
{
    mockArduino.get().digitalWrite(pin, val);
}
inline unsigned long micros()
{
    return mockArduino.get().micros();
}
inline unsigned long millis()
{
    return mockArduino.get().millis();
}
inline int digitalRead(unsigned char pin)
{
    return mockArduino.get().digitalRead(pin);
}
inline void gpio_hold_en(gpio_num_t gpio_num)
{
    mockArduino.get().gpio_hold_en(gpio_num);
}
inline unsigned short analogRead(unsigned char pin)
{
    return mockArduino.get().analogRead(pin);
}
inline void delay(unsigned int delay)
{
    mockArduino.get().delay(delay);
}
inline void vTaskDelete(TaskHandle_t xTaskToDelete)
{
    mockArduino.get().vTaskDelete(xTaskToDelete);
}

inline BaseType_t xTaskCreatePinnedToCore(TaskFunction_t pvTaskCode,
                                          const char *const pcName,
                                          const unsigned int usStackDepth,
                                          void *const pvParameters,
                                          UBaseType_t uxPriority,
                                          TaskHandle_t *const pvCreatedTask,
                                          const BaseType_t xCoreID)
{
    pvTaskCode(pvParameters);
    return mockArduino.get().xTaskCreatePinnedToCore(
        pvTaskCode,
        pcName,
        usStackDepth,
        pvParameters,
        uxPriority,
        pvCreatedTask,
        xCoreID);
}

inline void timerAttachInterrupt(hw_timer_t *timer, voidFuncPtr userFunc) {}
inline void timerAlarm(hw_timer_t *timer, unsigned long long alarm_value, bool autoreload, unsigned long long reload_count) {}
inline hw_timer_t *timerBegin(unsigned int frequency)
{
    return nullptr;
}

inline void esp_restart() {}

class HardwareSerial : public Print
{
protected:
    ~HardwareSerial() = default;

public:
    // NOLINTNEXTLINE(readability-magic-numbers)
    virtual void begin(unsigned long baud, unsigned int config = 134'217'756U, char rxPin = -1, char txPin = -1, bool invert = false, unsigned long timeout_ms = 20'000UL, unsigned char rxfifo_full_thrhd = 112) {}
    virtual void end(bool fullyTerminate = true) {}
    virtual void updateBaudRate(unsigned long baud) {}
    virtual int available() { return 0; }
    virtual int availableForWrite() { return 0; }
    // NOLINTNEXTLINE(modernize-avoid-variadic-functions)
    void printf(const char *const format, ...) {}
    virtual void flush() {}
    explicit operator bool()
    {
        return static_cast<bool>(available());
    }
};
extern fakeit::Mock<HardwareSerial> mockSerial;
extern HardwareSerial &Serial;

#pragma GCC diagnostic pop

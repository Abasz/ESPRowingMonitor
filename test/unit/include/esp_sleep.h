#pragma once

#include <cstdint>

#include "./Arduino.h"
#include "./soc/gpio_num.h"

// NOLINTBEGIN(cppcoreguidelines-use-enum-class,performance-enum-size)
enum esp_sleep_source_t
{
    ESP_SLEEP_WAKEUP_UNDEFINED,       //!< In case of deep sleep, reset was not caused by exit from deep sleep
    ESP_SLEEP_WAKEUP_ALL,             //!< Not a wakeup cause, used to disable all wakeup sources with esp_sleep_disable_wakeup_source
    ESP_SLEEP_WAKEUP_EXT0,            //!< Wakeup caused by external signal using RTC_IO
    ESP_SLEEP_WAKEUP_EXT1,            //!< Wakeup caused by external signal using RTC_CNTL
    ESP_SLEEP_WAKEUP_TIMER,           //!< Wakeup caused by timer
    ESP_SLEEP_WAKEUP_TOUCHPAD,        //!< Wakeup caused by touchpad
    ESP_SLEEP_WAKEUP_ULP,             //!< Wakeup caused by ULP program
    ESP_SLEEP_WAKEUP_GPIO,            //!< Wakeup caused by GPIO (light sleep only on ESP32, S2 and S3)
    ESP_SLEEP_WAKEUP_UART,            //!< Wakeup caused by UART0 (light sleep only)
    ESP_SLEEP_WAKEUP_UART1,           //!< Wakeup caused by UART1 (light sleep only)
    ESP_SLEEP_WAKEUP_UART2,           //!< Wakeup caused by UART2 (light sleep only)
    ESP_SLEEP_WAKEUP_WIFI,            //!< Wakeup caused by WIFI (light sleep only)
    ESP_SLEEP_WAKEUP_COCPU,           //!< Wakeup caused by COCPU int
    ESP_SLEEP_WAKEUP_COCPU_TRAP_TRIG, //!< Wakeup caused by COCPU crash
    ESP_SLEEP_WAKEUP_BT,              //!< Wakeup caused by BT (light sleep only)
    ESP_SLEEP_WAKEUP_VAD,             //!< Wakeup caused by VAD
    ESP_SLEEP_WAKEUP_VBAT_UNDER_VOLT, //!< Wakeup caused by VDD_BAT under voltage.
    ESP_SLEEP_WAKEUP_USB,             //!< Wakeup caused by USB HS (light sleep only)
};
// NOLINTEND(cppcoreguidelines-use-enum-class,performance-enum-size)

using esp_sleep_wakeup_cause_t = esp_sleep_source_t;

inline unsigned int esp_sleep_get_wakeup_causes()
{
    return mockArduino.get().esp_sleep_get_wakeup_causes();
}

inline void esp_sleep_enable_ext0_wakeup(gpio_num_t gpio_num, int level)
{
    mockArduino.get().esp_sleep_enable_ext0_wakeup(gpio_num, level);
}

inline void esp_deep_sleep_start()
{
    mockArduino.get().esp_deep_sleep_start();
}

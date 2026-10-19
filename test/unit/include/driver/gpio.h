#pragma once

#include "../esp_err.h"

#include "../Arduino.h"

constexpr bool GPIO_IS_VALID_OUTPUT_GPIO(const gpio_num_t gpio_num)
{
    return gpio_num >= 0;
}

inline void gpio_deep_sleep_hold_en()
{
    mockArduino.get().gpio_deep_sleep_hold_en();
}

inline esp_err_t gpio_pullup_en(gpio_num_t gpio_num)
{
    return mockArduino.get().gpio_pullup_en(gpio_num);
}

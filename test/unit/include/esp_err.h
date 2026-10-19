// NOLINTBEGIN
#pragma once

#include "Arduino.h"

using esp_err_t = int;

inline constexpr esp_err_t ESP_OK = 0;
inline constexpr esp_err_t ESP_FAIL = -1;
inline constexpr esp_err_t ESP_ERR_NOT_FOUND = 0x105;

inline void ESP_ERROR_CHECK(const esp_err_t errorCode)
{
    if (errorCode == ESP_OK)
    {
        return;
    }

    mockArduino.get().abort(errorCode);
    throw false;
}
// NOLINTEND
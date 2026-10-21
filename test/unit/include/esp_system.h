#pragma once

#include "Arduino.h"

inline void esp_restart()
{
    mockArduino.get().esp_restart();
}

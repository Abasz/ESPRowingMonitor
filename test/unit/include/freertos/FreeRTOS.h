#pragma once

#include "../Arduino.h"

struct portMUX_TYPE
{
    unsigned int owner;
    unsigned int count;
};

#define portMUX_INITIALIZER_UNLOCKED {.owner = 0xB33FFFFFU, .count = 0U}

inline void vPortEnterCriticalSafe(portMUX_TYPE *const mux)
{
    mockArduino.get().vPortEnterCriticalSafe(mux);
}

inline void vPortExitCriticalSafe(portMUX_TYPE *const mux)
{
    mockArduino.get().vPortExitCriticalSafe(mux);
}

inline void portENTER_CRITICAL_SAFE(portMUX_TYPE *const mux)
{
    vPortEnterCriticalSafe(mux);
}

inline void portEXIT_CRITICAL_SAFE(portMUX_TYPE *const mux)
{
    vPortExitCriticalSafe(mux);
}

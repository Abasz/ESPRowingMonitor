// NOLINTBEGIN
#pragma once

#include "../Arduino.h"

struct portMUX_TYPE
{
    unsigned int owner;
    unsigned int count;
};

#define portMUX_INITIALIZER_UNLOCKED {.owner = 0xB33FFFFF, .count = 0}

#define portENTER_CRITICAL_SAFE(mux) vPortEnterCriticalSafe(mux)
#define portEXIT_CRITICAL_SAFE(mux) vPortExitCriticalSafe(mux)

inline void vPortEnterCriticalSafe(portMUX_TYPE *mux)
{
    mockArduino.get().vPortEnterCriticalSafe(mux);
}

inline void vPortExitCriticalSafe(portMUX_TYPE *mux)
{
    mockArduino.get().vPortExitCriticalSafe(mux);
}
// NOLINTEND

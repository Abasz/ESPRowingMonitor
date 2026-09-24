#pragma once

#include "freertos/FreeRTOS.h"

class CriticalSection
{
    portMUX_TYPE &mux;

public:
    [[nodiscard]] explicit CriticalSection(portMUX_TYPE &_mux) : mux(_mux)
    {
        portENTER_CRITICAL_SAFE(&mux);
    }

    ~CriticalSection()
    {
        portEXIT_CRITICAL_SAFE(&mux);
    }

    CriticalSection(const CriticalSection &) = delete;
    CriticalSection &operator=(const CriticalSection &) = delete;
    CriticalSection(CriticalSection &&) = delete;
    CriticalSection &operator=(CriticalSection &&) = delete;
};

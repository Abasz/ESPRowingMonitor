#pragma once

struct portMUX_TYPE
{
    unsigned int owner;
    unsigned int count;
};

#define portMUX_INITIALIZER_UNLOCKED {.owner = 0xB33FFFFFU, .count = 0U}

inline void portENTER_CRITICAL_SAFE([[maybe_unused]] portMUX_TYPE *const mux)
{
}

inline void portEXIT_CRITICAL_SAFE([[maybe_unused]] portMUX_TYPE *const mux)
{
}

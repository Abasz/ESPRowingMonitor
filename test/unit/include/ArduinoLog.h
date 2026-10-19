#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wformat-security"
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#pragma once

#include <cstdio>

#include "Arduino.h"

#include "./test.settings.h"

using printfunction = void (*)(Print *, int);

enum class ArduinoLogLevel : unsigned char
{
    LogLevelSilent = 0,
    LogLevelFatal = 1,
    LogLevelError = 2,
    LogLevelWarning = 3,
    LogLevelInfo = 4,
    LogLevelNotice = 4, // Same as INFO, kept for backward compatibility
    LogLevelTrace = 5,
    LogLevelVerbose = 6
};

// NOLINTBEGIN(cppcoreguidelines-pro-type-vararg)
class Logging
{
public:
    virtual ~Logging() = default;

    template <class T, typename... Args>
    void infoln(T msg, Args... args)
    {
        if constexpr (DEFAULT_CPS_LOGGING_LEVEL >= ArduinoLogLevel::LogLevelInfo)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }

    template <class T, typename... Args>
    void verboseln(T msg, Args... args)
    {
        if constexpr (DEFAULT_CPS_LOGGING_LEVEL >= ArduinoLogLevel::LogLevelVerbose)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }

    template <class T, typename... Args>
    void traceln(T msg, Args... args)
    {
        if constexpr (DEFAULT_CPS_LOGGING_LEVEL >= ArduinoLogLevel::LogLevelTrace)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }

    template <class T, typename... Args>
    void warningln(T msg, Args... args)
    {
        if constexpr (DEFAULT_CPS_LOGGING_LEVEL >= ArduinoLogLevel::LogLevelWarning)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }

    template <class T, typename... Args>
    void errorln(T msg, Args... args)
    {
        if constexpr (DEFAULT_CPS_LOGGING_LEVEL >= ArduinoLogLevel::LogLevelError)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }

    virtual void setLevel(ArduinoLogLevel level) {}
    void begin(ArduinoLogLevel level, Print *logOutput, bool showLevel = true) {}
    void setPrefix(printfunction prefixFunction) {}
};
// NOLINTEND(cppcoreguidelines-pro-type-vararg)

extern Logging Log;

#pragma GCC diagnostic pop

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-security"
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#pragma once

#include <cstdio>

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
    static constexpr ArduinoLogLevel level = ArduinoLogLevel::LogLevelTrace;

public:
    template <class T, typename... Args>
    void infoln(T msg, Args... args)
    {
        if constexpr (level >= ArduinoLogLevel::LogLevelInfo)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }

    template <class T, typename... Args>
    void verboseln(T msg, Args... args)
    {
        if constexpr (level >= ArduinoLogLevel::LogLevelVerbose)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }

    template <class T, typename... Args>
    void traceln(T msg, Args... args)
    {
        if constexpr (level >= ArduinoLogLevel::LogLevelTrace)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }

    template <class T, typename... Args>
    void warningln(T msg, Args... args)
    {
        if constexpr (level >= ArduinoLogLevel::LogLevelWarning)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }

    template <class T, typename... Args>
    void errorln(T msg, Args... args)
    {
        if constexpr (level >= ArduinoLogLevel::LogLevelError)
        {
            std::printf(msg, args...);
            std::printf("\n");
        }
    }
};
// NOLINTEND(cppcoreguidelines-pro-type-vararg)

extern Logging Log;

#pragma GCC diagnostic pop

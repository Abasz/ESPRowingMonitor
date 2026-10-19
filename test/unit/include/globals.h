#pragma once

#include <concepts>
#include <string>

#include "fakeit.hpp" // IWYU pragma: keep

class Globals
{
protected:
    ~Globals() = default;

public:
    virtual void setupRotationCapture() = 0;
    virtual void attachRotationInterrupt() = 0;
    virtual void detachRotationInterrupt() = 0;
    virtual void restartWithDelay(unsigned long millis = 0) = 0;
};

extern fakeit::Mock<Globals> mockGlobals;

void setupRotationCapture();
void attachRotationInterrupt();
void detachRotationInterrupt();
void restartWithDelay(unsigned long millis = 0);

std::string generateSerial();

static constexpr unsigned char generatedSerialLength = 6U;

consteval bool isOdd(unsigned long number)
{
    return number % 2 != 0;
};

template <typename T>
    requires std::totally_ordered<T>
constexpr bool
isInBounds(const T &value, const T &lower, const T &upper)
{
    return value >= lower && value <= upper;
}
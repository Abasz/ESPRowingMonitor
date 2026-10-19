#pragma once

#include <cstddef>
#include <string>

#include "fakeit.hpp"

using SdCsPin_t = unsigned char;
using oflag_t = int;

inline constexpr oflag_t O_RDONLY = 0;
inline constexpr oflag_t O_WRONLY = 1;
inline constexpr oflag_t O_RDWR = 2;

inline constexpr oflag_t O_READ = O_RDONLY;
inline constexpr oflag_t O_WRITE = O_WRONLY;
inline constexpr oflag_t O_AT_END = 0x4000;
inline constexpr oflag_t O_CREAT = 0x0200;

constexpr unsigned long SD_SCK_MHZ(const unsigned long maxMhz)
{
    constexpr unsigned long hzPerMhz = 1'000'000UL;

    return hzPerMhz * maxMhz;
}

inline constexpr unsigned char SHARED_SPI = 0;

class SdSpiConfig
{
public:
    SdSpiConfig(SdCsPin_t chipSelectPin, unsigned char opt, unsigned int maxSpeed) : csPin(chipSelectPin), options(opt), maxSck(maxSpeed) {}

    SdCsPin_t csPin;
    unsigned char options;
    unsigned int maxSck;
};

class File32;

class MockFile32
{
protected:
    ~MockFile32() = default;

public:
    [[nodiscard]] virtual bool isOpen() const = 0;
    [[nodiscard]] virtual bool openNext(File32 dirFile, oflag_t oflag) const = 0;
    virtual bool open(std::string path, oflag_t oflag) = 0;
    virtual bool close() = 0;
    virtual std::size_t write(const void *buf, std::size_t nbyte) = 0;
    virtual void println(unsigned long n) = 0;
    virtual void flush() = 0;
};
extern fakeit::Mock<MockFile32> mockFile32;

// NOLINTBEGIN(readability-convert-member-functions-to-static)
class File32
{
public:
    explicit operator bool() const
    {
        return isOpen();
    }
    bool operator==(const File32 &) const = default;
    [[nodiscard]] bool isOpen() const
    {
        return mockFile32.get().isOpen();
    };
    bool openNext(File32 *dirFile, oflag_t oflag) const
    {
        return mockFile32.get().openNext(*dirFile, oflag);
    };
    bool open(const char *path, oflag_t oflag)
    {

        return mockFile32.get().open(std::string(path), oflag);
    };
    bool close()
    {
        return mockFile32.get().close();
    };
    std::size_t write(const void *buf, std::size_t nbyte)
    {
        return mockFile32.get().write(buf, nbyte);
    };
    void println(unsigned long n)
    {
        mockFile32.get().println(n);
    };
    void flush()
    {
        mockFile32.get().flush();
    };
};

class MockSdFat32
{
protected:
    ~MockSdFat32() = default;

public:
    virtual bool begin(SdSpiConfig spiConfig) = 0;
    virtual File32 open(const char *path, unsigned char mode) = 0;
    virtual void end() = 0;
};
extern fakeit::Mock<MockSdFat32> mockSdFat32;

class SdFat32
{
public:
    bool begin(SdSpiConfig spiConfig)
    {
        return mockSdFat32.get().begin(spiConfig);
    };
    File32 open(const char *path, unsigned char mode)
    {
        return mockSdFat32.get().open(path, mode);
    };
    void end()
    {
        mockSdFat32.get().end();
    };
};
// NOLINTEND(readability-convert-member-functions-to-static)

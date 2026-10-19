#pragma once
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

#include <cstddef>

#include "fakeit.hpp" // IWYU pragma: keep

inline constexpr int UPDATE_ERROR_OK = 0;
inline constexpr int UPDATE_ERROR_WRITE = 1;
inline constexpr int UPDATE_ERROR_ERASE = 2;
inline constexpr int UPDATE_ERROR_READ = 3;
inline constexpr int UPDATE_ERROR_SPACE = 4;
inline constexpr int UPDATE_ERROR_SIZE = 5;
inline constexpr int UPDATE_ERROR_STREAM = 6;
inline constexpr int UPDATE_ERROR_MD5 = 7;
inline constexpr int UPDATE_ERROR_MAGIC_BYTE = 8;
inline constexpr int UPDATE_ERROR_ACTIVATE = 9;
inline constexpr int UPDATE_ERROR_NO_PARTITION = 10;
inline constexpr int UPDATE_ERROR_BAD_ARGUMENT = 11;
inline constexpr int UPDATE_ERROR_ABORT = 12;

inline constexpr int ESP_ROM_MD5_DIGEST_LEN = 16;

class UpdateClass
{
protected:
    ~UpdateClass() = default;

public:
    UpdateClass();

    /*
      Call this to check the space needed for the update
      Will return false if there is not enough space
    */
    virtual bool begin(std::size_t size) { return true; };

    /*
      Writes a buffer to the flash and increments the address
      Returns the amount written
    */
    virtual std::size_t write(unsigned char *data, std::size_t len) { return 0; };

    /*
      If all bytes are written
      this call will write the config to eboot
      and return true
      If there is already an update running but is not finished and !evenIfRemaining
      or there is an error
      this will clear everything and return false
      the last error is available through getError()
      evenIfRemaining is helpfull when you update without knowing the final size first
    */
    virtual bool end(bool evenIfRemaining = false) { return true; };

    /*
      Aborts the running update
    */
    virtual void abort() {};

    virtual const char *errorString() { return nullptr; };

    /*
      sets the expected MD5 for the firmware (hexString)
    */
    virtual bool setMD5(const char *expected_md5) { return true; };

    // Helpers
    virtual bool hasError() { return false; };
    virtual unsigned char getError() { return 0; };
    virtual bool isRunning() { return true; };
    virtual std::size_t progress() { return 0; };
    virtual std::size_t remaining() { return 0; };
    virtual std::size_t size() { return 0; };
};

extern fakeit::Mock<UpdateClass> mockUpdate;
extern UpdateClass &Update;

#pragma GCC diagnostic pop

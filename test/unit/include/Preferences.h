#pragma once
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

#ifndef NAN
    #define NAN (__builtin_nanf(""))
#endif

class Preferences
{
    unsigned int _handle;
    bool _started;
    bool _readOnly;

public:
    Preferences();
    virtual ~Preferences() = default;

    virtual bool begin(const char *name, bool readOnly = false, const char *partition_label = "a") { return true; }
    virtual void end() {}

    // NOLINTBEGIN(readability-convert-member-functions-to-static)
    bool clear() { return true; }
    bool remove(const char *key) { return true; }
    // NOLINTEND(readability-convert-member-functions-to-static)

    virtual unsigned char putChar(const char *key, char value) { return 1; }
    virtual unsigned char putUChar(const char *key, unsigned char value) { return 1; }
    virtual unsigned char putShort(const char *key, short value) { return 1; }
    virtual unsigned char putUShort(const char *key, unsigned short value) { return 1; }
    virtual unsigned char putInt(const char *key, int value) { return 1; }
    virtual unsigned char putUInt(const char *key, unsigned int value) { return 1; }
    virtual unsigned char putLong(const char *key, long value) { return 1; }
    virtual unsigned char putULong(const char *key, unsigned int value) { return 1; }
    virtual unsigned char putLong64(const char *key, long long value) { return 1; }
    virtual unsigned char putULong64(const char *key, unsigned long long value) { return 1; }
    virtual unsigned char putFloat(const char *key, float value) { return 1; }
    virtual unsigned char putDouble(const char *key, double value) { return 1; }
    virtual unsigned char putBool(const char *key, bool value) { return 1; }
    virtual unsigned char putString(const char *key, const char *value) { return 1; }
    // unsigned char putString(const char *key, String value);
    virtual unsigned char putBytes(const char *key, const void *value, unsigned char len) { return 1; }

    virtual bool isKey(const char *key) { return true; }
    // PreferenceType getType(const char *key);
    virtual char getChar(const char *key, char defaultValue = 0) { return 1; }
    virtual unsigned char getUChar(const char *key, unsigned char defaultValue = 0) { return 1; }
    virtual short getShort(const char *key, short defaultValue = 0) { return 1; }
    virtual unsigned short getUShort(const char *key, unsigned short defaultValue = 0) { return 1; }
    virtual int getInt(const char *key, int defaultValue = 0) { return 1; }
    virtual unsigned int getUInt(const char *key, unsigned int defaultValue = 0) { return 1; }
    virtual int getLong(const char *key, int defaultValue = 0) { return 1; }
    virtual unsigned int getULong(const char *key, unsigned int defaultValue = 0) { return 1; }
    virtual long long getLong64(const char *key, long long defaultValue = 0) { return 1; }
    virtual unsigned long long getULong64(const char *key, unsigned long long defaultValue = 0) { return 1; }
    virtual float getFloat(const char *key, float defaultValue = NAN) { return 1; }
    virtual double getDouble(const char *key, double defaultValue = NAN) { return 1; }
    virtual bool getBool(const char *key, bool defaultValue = false) { return true; }
    virtual unsigned char getString(const char *key, char *value, unsigned char maxLen) { return 1; }
    // String getString(const char *key, String defaultValue = String());
    virtual unsigned char getBytesLength(const char *key) { return 1; }
    virtual unsigned char getBytes(const char *key, void *buf, unsigned char maxLen) { return 1; }
    virtual unsigned char freeEntries() { return 1; }
};
#pragma GCC diagnostic pop

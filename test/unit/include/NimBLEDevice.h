// IWYU pragma: no_include <format>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma once

#include <array>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "fakeit.hpp"

/**
 * @brief Bluetooth TX power level(index), it's just a index corresponding to power(dbm).
 */
// NOLINTNEXTLINE(cppcoreguidelines-use-enum-class)
enum esp_power_level_t : unsigned char
{
    ESP_PWR_LVL_N12 = 0,               /*!< Corresponding to -12dbm */
    ESP_PWR_LVL_N9 = 1,                /*!< Corresponding to  -9dbm */
    ESP_PWR_LVL_N6 = 2,                /*!< Corresponding to  -6dbm */
    ESP_PWR_LVL_N3 = 3,                /*!< Corresponding to  -3dbm */
    ESP_PWR_LVL_N0 = 4,                /*!< Corresponding to   0dbm */
    ESP_PWR_LVL_P3 = 5,                /*!< Corresponding to  +3dbm */
    ESP_PWR_LVL_P6 = 6,                /*!< Corresponding to  +6dbm */
    ESP_PWR_LVL_P9 = 7,                /*!< Corresponding to  +9dbm */
    ESP_PWR_LVL_N14 = ESP_PWR_LVL_N12, /*!< Backward compatibility! Setting to -14dbm will actually result to -12dbm */
    ESP_PWR_LVL_N11 = ESP_PWR_LVL_N9,  /*!< Backward compatibility! Setting to -11dbm will actually result to  -9dbm */
    ESP_PWR_LVL_N8 = ESP_PWR_LVL_N6,   /*!< Backward compatibility! Setting to  -8dbm will actually result to  -6dbm */
    ESP_PWR_LVL_N5 = ESP_PWR_LVL_N3,   /*!< Backward compatibility! Setting to  -5dbm will actually result to  -3dbm */
    ESP_PWR_LVL_N2 = ESP_PWR_LVL_N0,   /*!< Backward compatibility! Setting to  -2dbm will actually result to   0dbm */
    ESP_PWR_LVL_P1 = ESP_PWR_LVL_P3,   /*!< Backward compatibility! Setting to  +1dbm will actually result to  +3dbm */
    ESP_PWR_LVL_P4 = ESP_PWR_LVL_P6,   /*!< Backward compatibility! Setting to  +4dbm will actually result to  +6dbm */
    ESP_PWR_LVL_P7 = ESP_PWR_LVL_P9,   /*!< Backward compatibility! Setting to  +7dbm will actually result to  +9dbm */
};

// NOLINTNEXTLINE(cppcoreguidelines-use-enum-class)
enum esp_ble_power_type_t : unsigned char
{
    ESP_BLE_PWR_TYPE_CONN_HDL0 = 0, /*!< For connection handle 0 */
    ESP_BLE_PWR_TYPE_CONN_HDL1 = 1, /*!< For connection handle 1 */
    ESP_BLE_PWR_TYPE_CONN_HDL2 = 2, /*!< For connection handle 2 */
    ESP_BLE_PWR_TYPE_CONN_HDL3 = 3, /*!< For connection handle 3 */
    ESP_BLE_PWR_TYPE_CONN_HDL4 = 4, /*!< For connection handle 4 */
    ESP_BLE_PWR_TYPE_CONN_HDL5 = 5, /*!< For connection handle 5 */
    ESP_BLE_PWR_TYPE_CONN_HDL6 = 6, /*!< For connection handle 6 */
    ESP_BLE_PWR_TYPE_CONN_HDL7 = 7, /*!< For connection handle 7 */
    ESP_BLE_PWR_TYPE_CONN_HDL8 = 8, /*!< For connection handle 8 */
    ESP_BLE_PWR_TYPE_ADV = 9,       /*!< For advertising */
    ESP_BLE_PWR_TYPE_SCAN = 10,     /*!< For scan */
    ESP_BLE_PWR_TYPE_DEFAULT = 11,  /*!< For default, if not set other, it will use default value */
    ESP_BLE_PWR_TYPE_NUM = 12,      /*!< TYPE numbers */
};

struct ble_gap_conn_desc
{
    unsigned short conn_handle;
};

// NOLINTNEXTLINE(cppcoreguidelines-use-enum-class,performance-enum-size)
enum NIMBLE_PROPERTY : unsigned short
{
    READ = 0x0002,
    WRITE_NR = 0x0004,
    WRITE = 0x0008,
    NOTIFY = 0x0010,
    INDICATE = 0x0020,
};

class NimBLEAttValue
{
private:
    std::vector<unsigned char> _data;

public:
    NimBLEAttValue(std::initializer_list<unsigned char> initList)
    {
        _data.assign(std::cbegin(initList), std::cend(initList));
    }

    [[nodiscard]] std::size_t size() const
    {
        return _data.size();
    }

    [[nodiscard]] const unsigned char *data() const
    {
        return _data.data();
    }

    [[nodiscard]] const unsigned char *end() const
    {
        return std::to_address(std::cend(_data));
    }

    unsigned char operator[](std::size_t index) const
    {
        return _data.at(index);
    }

    void push_back(unsigned char newElement)
    {
        _data.push_back(newElement);
    }

    void insert(std::vector<unsigned char> &newRange)
    {
        _data.insert(std::cend(_data), std::cbegin(newRange), std::cend(newRange));
    }
};

class NimBLEUUID
{
public:
    std::string uuid;

    explicit NimBLEUUID(std::string _uuid) : uuid(std::move(_uuid)) {}
    explicit NimBLEUUID(const unsigned short _uuid) : uuid(std::to_string(_uuid)) {}
    explicit NimBLEUUID(const unsigned int _uuid) : uuid(std::to_string(_uuid)) {}

    [[nodiscard]] std::string toString() const
    {
        return uuid;
    };
};

class NimBLEConnInfo
{
protected:
    ~NimBLEConnInfo() = default;

public:
    virtual unsigned short getConnHandle() = 0;
};

class NimBLEService;
class NimBLEServer;
class NimBLECharacteristic;

class NimBLEServerCallbacks
{
protected:
    ~NimBLEServerCallbacks() = default;

public:
    virtual void onConnect(NimBLEServer *pServer, NimBLEConnInfo &connInfo) {};
    virtual void onDisconnect(NimBLEServer *pServer, NimBLEConnInfo &connInfo, int reason) {};
};

class NimBLECharacteristicCallbacks
{
protected:
    ~NimBLECharacteristicCallbacks() = default;

public:
    virtual void onWrite(NimBLECharacteristic *pCharacteristic, NimBLEConnInfo &connInfo) {};
    virtual void onSubscribe(NimBLECharacteristic *pCharacteristic, NimBLEConnInfo &connInfo, unsigned short subValue) {};
};

class NimBLEServer
{
protected:
    ~NimBLEServer() = default;

public:
    NimBLEServerCallbacks *callbacks = nullptr;
    bool deleteCallbacks = true;

    virtual void createServer() = 0;

    virtual void start() = 0;
    virtual NimBLEService *createService(std::string uuid) = 0;
    virtual NimBLEService *createService(unsigned short uuid) = 0;
    virtual unsigned char getConnectedCount() = 0;
    virtual void init(std::string deviceName) = 0;
    virtual void setPower(int powerLevel) = 0;
    virtual void setSecurityAuth(bool bonding, bool middleProtection, bool secureConnection) = 0;
    virtual void advertiseOnDisconnect(bool restart) = 0;
    virtual void sendServiceChangedIndication() = 0;
    void setCallbacks(NimBLEServerCallbacks *pCallbacks, const bool _deleteCallbacks = true)
    {
        callbacks = pCallbacks;
        deleteCallbacks = _deleteCallbacks;
    };
    virtual unsigned short getPeerMTU(unsigned short conn_id) = 0;
};
extern fakeit::Mock<NimBLEServer> mockNimBLEServer;

class NimBLECharacteristic
{
protected:
    ~NimBLECharacteristic() = default;

public:
    NimBLECharacteristicCallbacks *callbacks = nullptr;

    virtual NimBLEAttValue getValue() = 0;

    virtual void setValue(unsigned int value) = 0;
    virtual void setValue(unsigned short value) = 0;
    virtual void setValue(unsigned char value) = 0;
    virtual void setValue(const unsigned char *data, std::size_t length) = 0;
    virtual void setValue(std::string value) = 0;
    virtual void setValue(std::span<const std::byte> value) = 0;
    // NOLINTBEGIN(readability-magic-numbers)
    virtual void setValue(std::array<unsigned char, 1U> value) = 0;
    virtual void setValue(std::array<unsigned char, 3U> value) = 0;
    virtual void setValue(std::array<unsigned char, 8U> value) = 0;
    virtual void setValue(std::array<unsigned char, 11U> value) = 0;
    virtual void setValue(std::array<unsigned char, 14U> value) = 0;
    virtual void setValue(std::array<unsigned char, 18U> value) = 0;
    // NOLINTEND(readability-magic-numbers)
    virtual void setCallbacks(NimBLECharacteristicCallbacks *pCallbacks)
    {
        callbacks = pCallbacks;
    };
    virtual void notify() = 0;
    virtual void indicate() = 0;

    virtual std::size_t getSubscribedCount() = 0;
    virtual NimBLEService *getService() = 0;
    virtual NimBLEUUID getUUID() = 0;
    void subscribe(const unsigned short clientId, const unsigned short subValue)
    {
        fakeit::Mock<NimBLEConnInfo> mockConnInfo;
        fakeit::When(Method(mockConnInfo, getConnHandle)).Return(clientId);
        callbacks->onSubscribe(this, mockConnInfo.get(), subValue);
    };
};
extern fakeit::Mock<NimBLECharacteristic> mockNimBLECharacteristic;

class NimBLEService
{
protected:
    ~NimBLEService() = default;

public:
    virtual NimBLECharacteristic *createCharacteristic(unsigned short uuid, unsigned int properties) = 0;
    virtual NimBLECharacteristic *createCharacteristic(std::string uuid, unsigned int properties) = 0;
    virtual NimBLEServer *getServer() = 0;
};
extern fakeit::Mock<NimBLEService> mockNimBLEService;

class NimBLEAdvertising
{
protected:
    ~NimBLEAdvertising() = default;

public:
    virtual bool start() = 0;
    virtual bool stop() = 0;
    virtual void setAppearance(unsigned short appearance) = 0;
    virtual void addServiceUUID(unsigned short uuid) = 0;
    virtual void setServiceData(unsigned short uuid, std::string data) = 0;
    virtual void setName(std::string deviceName) = 0;
    virtual void enableScanResponse(bool enable) = 0;
};
extern fakeit::Mock<NimBLEAdvertising> mockNimBLEAdvertising;

class NimBLEDevice
{
public:
    static NimBLEServer *createServer()
    {
        mockNimBLEServer.get().createServer();

        return &mockNimBLEServer.get();
    }
    static NimBLEServer *getServer()
    {
        return &mockNimBLEServer.get();
    }

    static NimBLEAdvertising *getAdvertising()
    {
        return &mockNimBLEAdvertising.get();
    }

    static void init(const std::string &deviceName)
    {
        mockNimBLEServer.get().init(deviceName);
    }

    static void setPower(int powerLevel)
    {
        mockNimBLEServer.get().setPower(powerLevel);
    }

    static void setSecurityAuth(bool bonding, bool middleProtection, bool secureConnection)
    {
        mockNimBLEServer.get().setSecurityAuth(bonding, middleProtection, secureConnection);
    };
};
#pragma GCC diagnostic pop

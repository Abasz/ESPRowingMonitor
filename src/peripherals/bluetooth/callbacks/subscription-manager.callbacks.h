// IWYU pragma: no_include <format>
#pragma once

#include <vector>

#include "NimBLEDevice.h"

class SubscriptionManagerCallbacks final : public NimBLECharacteristicCallbacks
{
    std::vector<unsigned short> clientIds;

public:
    SubscriptionManagerCallbacks();

    void onSubscribe(NimBLECharacteristic *pCharacteristic, NimBLEConnInfo &connInfo, unsigned short subValue) override;

    [[nodiscard]] const std::vector<unsigned short> &getClientIds() const;
};

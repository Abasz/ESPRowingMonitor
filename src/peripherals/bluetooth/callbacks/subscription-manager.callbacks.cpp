#include <algorithm>
#include <vector>

#include "NimBLEDevice.h"

#include "./subscription-manager.callbacks.h"

#include "../../../utils/configuration.h"

SubscriptionManagerCallbacks::SubscriptionManagerCallbacks()
{
    clientIds.reserve(Configurations::maxConnectionCount);
}

void SubscriptionManagerCallbacks::onSubscribe([[maybe_unused]] NimBLECharacteristic *const pCharacteristic, NimBLEConnInfo &connInfo, const unsigned short subValue)
{
    const auto connectionHandle = connInfo.getConnHandle();

    if (subValue == 0U)
    {
        std::erase(clientIds, connectionHandle);

        return;
    }

    if (std::ranges::contains(clientIds, connectionHandle))
    {
        return;
    }

    // The loop task reads the list without a lock, so it must never grow past the reserved capacity and reallocate. Though this should never happen because we do not advertise after reaching the max connection count, we still check here to be safe.
    if (clientIds.size() >= Configurations::maxConnectionCount)
    {
        return;
    }

    clientIds.push_back(connectionHandle);
}

const std::vector<unsigned short> &SubscriptionManagerCallbacks::getClientIds() const
{
    return clientIds;
}

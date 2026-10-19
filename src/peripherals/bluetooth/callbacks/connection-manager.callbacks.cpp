#include <atomic>

#include "ArduinoLog.h"
#include "NimBLEDevice.h"

#include "./connection-manager.callbacks.h"

#include "../../../utils/configuration.h"

void ConnectionManagerCallbacks::onConnect(NimBLEServer *pServer, NimBLEConnInfo &connInfo)
{
    const auto currentConnectionCount = pServer->getConnectedCount();
    connectionCount.store(currentConnectionCount, std::memory_order_relaxed);
    Log.verboseln("Device connected, handle: %d, total connections: %d", connInfo.getConnHandle(), currentConnectionCount);

    if (currentConnectionCount >= Configurations::maxConnectionCount)
    {
        return;
    }

    auto *const advertising = NimBLEDevice::getAdvertising();
    const auto isStopped = advertising->stop();
    const auto isStarted = advertising->start();

    Log.verboseln("Advertising restarted (stopped)%T, (started)%T", isStopped, isStarted);
}

void ConnectionManagerCallbacks::onDisconnect(NimBLEServer *pServer, NimBLEConnInfo &connInfo, [[maybe_unused]] int reason)
{
    const auto currentConnectionCount = pServer->getConnectedCount();
    connectionCount.store(currentConnectionCount, std::memory_order_relaxed);

    Log.verboseln("Device disconnected, handle: %d, remaining connections: %d", connInfo.getConnHandle(), currentConnectionCount);
}

unsigned char ConnectionManagerCallbacks::getConnectionCount() const
{
    return connectionCount.load(std::memory_order_relaxed);
}
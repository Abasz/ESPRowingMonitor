#include "ArduinoLog.h"
#include "NimBLEDevice.h"

#include "./connection-manager.callbacks.h"

#include "../../../utils/configuration.h"

void ConnectionManagerCallbacks::onConnect(NimBLEServer *pServer, NimBLEConnInfo &connInfo)
{
    connectionCount = pServer->getConnectedCount();
    Log.verboseln("Device connected, handle: %d, total connections: %d", connInfo.getConnHandle(), connectionCount);

    if (connectionCount >= Configurations::maxConnectionCount)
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
    connectionCount = pServer->getConnectedCount();

    Log.verboseln("Device disconnected, handle: %d, remaining connections: %d", connInfo.getConnHandle(), connectionCount);
}

unsigned char ConnectionManagerCallbacks::getConnectionCount() const
{
    return connectionCount;
}
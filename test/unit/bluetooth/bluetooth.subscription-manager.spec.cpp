// IWYU pragma: no_include <string>
#include <vector>

#include "catch2/catch_test_macros.hpp"
#include "fakeit.hpp"

#include "../include/NimBLEDevice.h"

#include "../../../src/peripherals/bluetooth/callbacks/subscription-manager.callbacks.h"
#include "../../../src/utils/configuration.h"

using namespace fakeit;

TEST_CASE("SubscriptionManagerCallbacks", "[callbacks]")
{
    mockNimBLECharacteristic.Reset();

    Mock<NimBLEConnInfo> mockConnectionInfo;

    When(Method(mockConnectionInfo, getConnHandle)).AlwaysReturn(0x0100);

    SubscriptionManagerCallbacks subscriptionManagerCallbacks;

    SECTION("onSubscribe method should")
    {
        SECTION("add the full 16-bit handle of the subscribing connection")
        {
            subscriptionManagerCallbacks.onSubscribe(&mockNimBLECharacteristic.get(), mockConnectionInfo.get(), 1);

            REQUIRE(subscriptionManagerCallbacks.getClientIds() == std::vector<unsigned short>{0x0100});
        }

        SECTION("add a connection only once when its subscription changes")
        {
            subscriptionManagerCallbacks.onSubscribe(&mockNimBLECharacteristic.get(), mockConnectionInfo.get(), 1);
            subscriptionManagerCallbacks.onSubscribe(&mockNimBLECharacteristic.get(), mockConnectionInfo.get(), 3);

            REQUIRE(subscriptionManagerCallbacks.getClientIds().size() == 1U);
        }

        SECTION("ignore subscribers beyond the maximum connection count")
        {
            for (unsigned short handle = 0U; handle <= Configurations::maxConnectionCount; ++handle)
            {
                When(Method(mockConnectionInfo, getConnHandle)).AlwaysReturn(handle);

                subscriptionManagerCallbacks.onSubscribe(&mockNimBLECharacteristic.get(), mockConnectionInfo.get(), 1);
            }

            REQUIRE(subscriptionManagerCallbacks.getClientIds().size() == Configurations::maxConnectionCount);
        }

        SECTION("never reallocate the list when subscribers exceed the maximum connection count")
        {
            const auto *const reservedStorage = subscriptionManagerCallbacks.getClientIds().data();

            for (unsigned short handle = 0U; handle <= Configurations::maxConnectionCount; ++handle)
            {
                When(Method(mockConnectionInfo, getConnHandle)).AlwaysReturn(handle);

                subscriptionManagerCallbacks.onSubscribe(&mockNimBLECharacteristic.get(), mockConnectionInfo.get(), 1);
            }

            REQUIRE(subscriptionManagerCallbacks.getClientIds().capacity() >= Configurations::maxConnectionCount);
            REQUIRE(subscriptionManagerCallbacks.getClientIds().data() == reservedStorage);
        }

        SECTION("remove only the handle of the connection that unsubscribes")
        {
            Mock<NimBLEConnInfo> mockOtherConnectionInfo;
            When(Method(mockOtherConnectionInfo, getConnHandle)).AlwaysReturn(0x0200);

            subscriptionManagerCallbacks.onSubscribe(&mockNimBLECharacteristic.get(), mockConnectionInfo.get(), 1);
            subscriptionManagerCallbacks.onSubscribe(&mockNimBLECharacteristic.get(), mockOtherConnectionInfo.get(), 1);

            subscriptionManagerCallbacks.onSubscribe(&mockNimBLECharacteristic.get(), mockConnectionInfo.get(), 0);

            REQUIRE(subscriptionManagerCallbacks.getClientIds() == std::vector<unsigned short>{0x0200});
        }
    }
}

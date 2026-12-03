/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include <cstring>
#include <new>

#include "doctest/doctest.h"
#include "xeus/xcomm.hpp"

namespace xeus
{
    TEST_SUITE("xcomm")
    {
        TEST_CASE("unregister on destruction")
        {
            xcomm_manager manager;

            manager.register_comm_target(
                "test",
                [](xcomm&&, xmessage) {}
            );

            const auto* target = manager.target("test");
            REQUIRE(target != nullptr);

            // Use non-zero storage to expose missing member initialization.
            alignas(xcomm) unsigned char storage[sizeof(xcomm)];
            std::memset(storage, 1, sizeof(storage));

            auto* comm = new (storage) xcomm(target);
            auto id = comm->id();

            CHECK_EQ(manager.comms().count(id), 1u);

            comm->~xcomm();

            CHECK_EQ(manager.comms().count(id), 0u);
            CHECK(manager.comms().empty());
        }
    }
}

/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include "doctest/doctest.h"

#include <atomic>
#include <regex>
#include <string>
#include <thread>
#include <vector>

#include "xeus/xmessage.hpp"

namespace xeus
{
    namespace
    {
        bool is_valid_iso8601_utc(const std::string& ts)
        {
            static const std::regex pattern(
                R"(^\d{4}-(0[1-9]|1[0-2])-(0[1-9]|[12]\d|3[01])T([01]\d|2[0-3]):[0-5]\d:[0-6]\d\.\d+Z$)"
            );
            return std::regex_match(ts, pattern);
        }
    }

    TEST_SUITE("xmessage")
    {
        TEST_CASE("iso8601_now_format")
        {
            std::string ts = iso8601_now();
            REQUIRE(is_valid_iso8601_utc(ts));
        }

        TEST_CASE("iso8601_now_thread_safety")
        {
            static constexpr int num_threads = 8;
            static constexpr int iterations_per_thread = 500;
            std::atomic<int> invalid_count{0};
            std::vector<std::thread> threads;
            threads.reserve(num_threads);

            for (int t = 0; t < num_threads; ++t)
            {
                threads.emplace_back([&invalid_count]() {
                    for (int i = 0; i < iterations_per_thread; ++i)
                    {
                        if (!is_valid_iso8601_utc(iso8601_now()))
                        {
                            invalid_count.fetch_add(1, std::memory_order_relaxed);
                        }
                    }
                });
            }

            for (auto& th : threads)
            {
                th.join();
            }

            REQUIRE_EQ(invalid_count.load(), 0);
        }
    }
}

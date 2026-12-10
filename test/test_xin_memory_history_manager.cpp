/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay and Wolf Vollprecht    *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include "doctest/doctest.h"

#include <vector>
#include <array>
#include <string>

#include "nlohmann/json.hpp"

#include "xeus/xhistory_manager.hpp"

namespace nl = nlohmann;

namespace xeus
{
    using history_manager_ptr = std::unique_ptr<xhistory_manager>;
    using history_entry = std::tuple<int, int, std::pair<std::string, std::string>>;
    using history_type = std::vector<history_entry>;
    using short_entry = std::tuple<int, int, std::string>;
    using short_history_type = std::vector<short_entry>;

    TEST_SUITE("xin_memory_history_manager")
    {
        TEST_CASE("get_tail")
        {
            history_manager_ptr hist = xeus::make_in_memory_history_manager();
            hist->store_inputs(0, 1, "print(3)", "3");
            hist->store_inputs(0, 2, "a = 3", "");
            hist->store_inputs(0, 3, "print(a)", "3");
            hist->store_inputs(0, 4, "a", "3");

            SUBCASE("without output")
            {
                nl::json tail1 = hist->get_tail(1000, true, false);
                REQUIRE_EQ(tail1["status"], "ok");
                auto history1 = tail1["history"].get<short_history_type>();
                REQUIRE_EQ(history1.size(), std::size_t(4));
                REQUIRE_EQ(std::get<1>(history1[0]), 1);
                REQUIRE_EQ(std::get<2>(history1[0]), "print(3)");
                REQUIRE_EQ(std::get<1>(history1[1]), 2);
                REQUIRE_EQ(std::get<2>(history1[1]), "a = 3");
                REQUIRE_EQ(std::get<1>(history1[2]), 3);
                REQUIRE_EQ(std::get<2>(history1[2]), "print(a)");
                REQUIRE_EQ(std::get<1>(history1[3]), 4);
                REQUIRE_EQ(std::get<2>(history1[3]), "a");

                nl::json tail2 = hist->get_tail(2, true, false);
                REQUIRE_EQ(tail2["status"], "ok");
                auto history2 = tail2["history"].get<short_history_type>();
                REQUIRE_EQ(history2.size(), std::size_t(2));
                REQUIRE_EQ(std::get<1>(history2[0]), 3);
                REQUIRE_EQ(std::get<2>(history2[0]), "print(a)");
                REQUIRE_EQ(std::get<1>(history2[1]), 4);
                REQUIRE_EQ(std::get<2>(history2[1]), "a");
            }

            SUBCASE("with output")
            {
                nl::json tail1 = hist->get_tail(1000, true, true);
                REQUIRE_EQ(tail1["status"], "ok");
                auto history1 = tail1["history"].get<history_type>();
                REQUIRE_EQ(history1.size(), std::size_t(4));
                REQUIRE_EQ(std::get<1>(history1[0]), 1);
                REQUIRE_EQ(std::get<2>(history1[0]).first, "print(3)");
                REQUIRE_EQ(std::get<2>(history1[0]).second, "3");
                REQUIRE_EQ(std::get<1>(history1[1]), 2);
                REQUIRE_EQ(std::get<2>(history1[1]).first, "a = 3");
                REQUIRE_EQ(std::get<2>(history1[1]).second, "");
                REQUIRE_EQ(std::get<1>(history1[2]), 3);
                REQUIRE_EQ(std::get<2>(history1[2]).first, "print(a)");
                REQUIRE_EQ(std::get<2>(history1[2]).second, "3");
                REQUIRE_EQ(std::get<1>(history1[3]), 4);
                REQUIRE_EQ(std::get<2>(history1[3]).first, "a");
                REQUIRE_EQ(std::get<2>(history1[3]).second, "3");
            }
        }

        TEST_CASE("get_range")
        {
            history_manager_ptr hist = xeus::make_in_memory_history_manager();
            hist->store_inputs(0, 1, "print(3)", "3");
            hist->store_inputs(0, 2, "a = 3", "");
            hist->store_inputs(0, 3, "print(a)", "3");
            hist->store_inputs(0, 4, "a", "3");

            SUBCASE("single session line range without output")
            {
                nl::json range1 = hist->get_range(0, 1, 2, true, false);
                REQUIRE_EQ(range1["status"], "ok");
                auto history1 = range1["history"].get<short_history_type>();
                REQUIRE_EQ(history1.size(), std::size_t(1));
                REQUIRE_EQ(std::get<0>(history1[0]), 0);
                REQUIRE_EQ(std::get<1>(history1[0]), 1);
                REQUIRE_EQ(std::get<2>(history1[0]), "print(3)");

                nl::json range2 = hist->get_range(0, 1, 3, true, false);
                REQUIRE_EQ(range2["status"], "ok");
                auto history2 = range2["history"].get<short_history_type>();
                REQUIRE_EQ(history2.size(), std::size_t(2));
                REQUIRE_EQ(std::get<1>(history2[0]), 1);
                REQUIRE_EQ(std::get<2>(history2[0]), "print(3)");
                REQUIRE_EQ(std::get<1>(history2[1]), 2);
                REQUIRE_EQ(std::get<2>(history2[1]), "a = 3");

                nl::json range3 = hist->get_range(0, 2, 10, true, false);
                REQUIRE_EQ(range3["status"], "ok");
                auto history3 = range3["history"].get<short_history_type>();
                REQUIRE_EQ(history3.size(), std::size_t(3));
                REQUIRE_EQ(std::get<1>(history3[0]), 2);
                REQUIRE_EQ(std::get<1>(history3[1]), 3);
                REQUIRE_EQ(std::get<1>(history3[2]), 4);
            }

            SUBCASE("with output")
            {
                nl::json range = hist->get_range(0, 1, 3, true, true);
                REQUIRE_EQ(range["status"], "ok");
                auto history = range["history"].get<history_type>();
                REQUIRE_EQ(history.size(), std::size_t(2));
                REQUIRE_EQ(std::get<1>(history[0]), 1);
                REQUIRE_EQ(std::get<2>(history[0]).first, "print(3)");
                REQUIRE_EQ(std::get<2>(history[0]).second, "3");
                REQUIRE_EQ(std::get<1>(history[1]), 2);
                REQUIRE_EQ(std::get<2>(history[1]).first, "a = 3");
                REQUIRE_EQ(std::get<2>(history[1]).second, "");
            }

            SUBCASE("empty and out-of-range bounds")
            {
                nl::json empty_range = hist->get_range(0, 2, 2, true, false);
                REQUIRE_EQ(empty_range["status"], "ok");
                REQUIRE_EQ(empty_range["history"].get<short_history_type>().size(), std::size_t(0));

                nl::json past_end = hist->get_range(0, 10, 20, true, false);
                REQUIRE_EQ(past_end["status"], "ok");
                REQUIRE_EQ(past_end["history"].get<short_history_type>().size(), std::size_t(0));

                nl::json inverted = hist->get_range(0, 1000, 2, true, false);
                REQUIRE_EQ(inverted["status"], "error");
            }

            SUBCASE("non-contiguous line numbers")
            {
                history_manager_ptr sparse = xeus::make_in_memory_history_manager();
                sparse->store_inputs(0, 1, "x = 1");
                sparse->store_inputs(0, 3, "x = 3");
                sparse->store_inputs(0, 5, "x = 5");

                nl::json r1 = sparse->get_range(0, 1, 4, true, false);
                REQUIRE_EQ(r1["status"], "ok");
                auto h1 = r1["history"].get<short_history_type>();
                REQUIRE_EQ(h1.size(), std::size_t(2));
                REQUIRE_EQ(std::get<1>(h1[0]), 1);
                REQUIRE_EQ(std::get<2>(h1[0]), "x = 1");
                REQUIRE_EQ(std::get<1>(h1[1]), 3);
                REQUIRE_EQ(std::get<2>(h1[1]), "x = 3");

                // start > m_history.size() must still return line 5
                nl::json r2 = sparse->get_range(0, 5, 6, true, false);
                REQUIRE_EQ(r2["status"], "ok");
                auto h2 = r2["history"].get<short_history_type>();
                REQUIRE_EQ(h2.size(), std::size_t(1));
                REQUIRE_EQ(std::get<1>(h2[0]), 5);
                REQUIRE_EQ(std::get<2>(h2[0]), "x = 5");

                // gap with no stored line
                nl::json r3 = sparse->get_range(0, 2, 3, true, false);
                REQUIRE_EQ(r3["status"], "ok");
                REQUIRE_EQ(r3["history"].get<short_history_type>().size(), std::size_t(0));
            }

            SUBCASE("multiple sessions")
            {
                history_manager_ptr multi = xeus::make_in_memory_history_manager();
                multi->store_inputs(0, 1, "s0_l1");
                multi->store_inputs(0, 2, "s0_l2");
                multi->store_inputs(1, 1, "s1_l1");
                multi->store_inputs(1, 2, "s1_l2");

                nl::json s0 = multi->get_range(0, 1, 3, true, false);
                REQUIRE_EQ(s0["status"], "ok");
                auto h0 = s0["history"].get<short_history_type>();
                REQUIRE_EQ(h0.size(), std::size_t(2));
                REQUIRE_EQ(std::get<0>(h0[0]), 0);
                REQUIRE_EQ(std::get<1>(h0[0]), 1);
                REQUIRE_EQ(std::get<2>(h0[0]), "s0_l1");
                REQUIRE_EQ(std::get<0>(h0[1]), 0);
                REQUIRE_EQ(std::get<1>(h0[1]), 2);
                REQUIRE_EQ(std::get<2>(h0[1]), "s0_l2");

                nl::json s1 = multi->get_range(1, 1, 2, true, false);
                REQUIRE_EQ(s1["status"], "ok");
                auto h1 = s1["history"].get<short_history_type>();
                REQUIRE_EQ(h1.size(), std::size_t(1));
                REQUIRE_EQ(std::get<0>(h1[0]), 1);
                REQUIRE_EQ(std::get<1>(h1[0]), 1);
                REQUIRE_EQ(std::get<2>(h1[0]), "s1_l1");

                nl::json s2 = multi->get_range(2, 1, 10, true, false);
                REQUIRE_EQ(s2["status"], "ok");
                REQUIRE_EQ(s2["history"].get<short_history_type>().size(), std::size_t(0));
            }

            SUBCASE("empty history")
            {
                history_manager_ptr empty = xeus::make_in_memory_history_manager();
                nl::json r = empty->get_range(0, 1, 10, true, false);
                REQUIRE_EQ(r["status"], "ok");
                REQUIRE_EQ(r["history"].get<short_history_type>().size(), std::size_t(0));
            }
        }

        TEST_CASE("search")
        {
            history_manager_ptr hist = xeus::make_in_memory_history_manager();
            hist->store_inputs(0, 1, "print(36)");
            hist->store_inputs(0, 2, "a = 3");
            hist->store_inputs(0, 3, "print(a)");
            hist->store_inputs(0, 4, "a");

            nl::json search1 = hist->search("print*", true, false, 10, false);
            REQUIRE_EQ(search1["status"], "ok");
            auto history1 = search1["history"].get<short_history_type>();
            REQUIRE_EQ(history1.size(), std::size_t(2));
            REQUIRE_EQ(std::get<1>(history1[0]), 1);
            REQUIRE_EQ(std::get<2>(history1[0]), "print(36)");
            REQUIRE_EQ(std::get<1>(history1[1]), 3);
            REQUIRE_EQ(std::get<2>(history1[1]), "print(a)");

            nl::json search2 = hist->search("print(*)", true, false, 10, false);
            REQUIRE_EQ(search2["status"], "ok");
            auto history2 = search2["history"].get<short_history_type>();
            REQUIRE_EQ(history2.size(), std::size_t(2));
            REQUIRE_EQ(std::get<1>(history2[0]), 1);
            REQUIRE_EQ(std::get<2>(history2[0]), "print(36)");
            REQUIRE_EQ(std::get<1>(history2[1]), 3);
            REQUIRE_EQ(std::get<2>(history2[1]), "print(a)");

            nl::json search3 = hist->search("print(?)", true, false, 10, false);
            REQUIRE_EQ(search3["status"], "ok");
            auto history3 = search3["history"].get<short_history_type>();
            REQUIRE_EQ(history3.size(), std::size_t(1));
            REQUIRE_EQ(std::get<1>(history3[0]), 3);
            REQUIRE_EQ(std::get<2>(history3[0]), "print(a)");

            nl::json search4 = hist->search("print*", true, false, 1, false);
            REQUIRE_EQ(search4["status"], "ok");
            auto history4 = search4["history"].get<short_history_type>();
            REQUIRE_EQ(history4.size(), std::size_t(1));
            REQUIRE_EQ(std::get<1>(history4[0]), 3);
            REQUIRE_EQ(std::get<2>(history4[0]), "print(a)");

            hist->store_inputs(0, 5, "print(a)");
            nl::json search5 = hist->search("print*", true, false, 10, false);
            REQUIRE_EQ(search5["status"], "ok");
            auto history5 = search5["history"].get<short_history_type>();
            REQUIRE_EQ(history5.size(), std::size_t(3));
            REQUIRE_EQ(std::get<1>(history5[0]), 1);
            REQUIRE_EQ(std::get<2>(history5[0]), "print(36)");
            REQUIRE_EQ(std::get<1>(history5[1]), 3);
            REQUIRE_EQ(std::get<2>(history5[1]), "print(a)");
            REQUIRE_EQ(std::get<1>(history5[2]), 5);
            REQUIRE_EQ(std::get<2>(history5[2]), "print(a)");

            nl::json search6 = hist->search("print*", true, false, 10, true);
            REQUIRE_EQ(search6["status"], "ok");
            auto history6 = search6["history"].get<short_history_type>();
            REQUIRE_EQ(history6.size(), std::size_t(2));
            REQUIRE_EQ(std::get<1>(history6[0]), 1);
            REQUIRE_EQ(std::get<2>(history6[0]), "print(36)");
            REQUIRE_EQ(std::get<1>(history6[1]), 5);
            REQUIRE_EQ(std::get<2>(history6[1]), "print(a)");

            SUBCASE("unique repeated identical input keeps most recent")
            {
                history_manager_ptr rep = xeus::make_in_memory_history_manager();
                for (int line = 1; line <= 5; ++line)
                {
                    rep->store_inputs(0, line, "6*7");
                }

                nl::json all = rep->search("6*7", true, false, 10, false);
                REQUIRE_EQ(all["status"], "ok");
                REQUIRE_EQ(all["history"].get<short_history_type>().size(), std::size_t(5));

                nl::json uniq = rep->search("6*7", true, false, 10, true);
                REQUIRE_EQ(uniq["status"], "ok");
                auto h = uniq["history"].get<short_history_type>();
                REQUIRE_EQ(h.size(), std::size_t(1));
                REQUIRE_EQ(std::get<0>(h[0]), 0);
                REQUIRE_EQ(std::get<1>(h[0]), 5);
                REQUIRE_EQ(std::get<2>(h[0]), "6*7");
            }

            SUBCASE("unique non-adjacent duplicates and n limit")
            {
                history_manager_ptr nonadj = xeus::make_in_memory_history_manager();
                nonadj->store_inputs(0, 1, "print(36)");
                nonadj->store_inputs(0, 2, "a = 3");
                nonadj->store_inputs(0, 3, "print(a)");
                nonadj->store_inputs(0, 4, "print(36)");
                nonadj->store_inputs(0, 5, "print(b)");
                nonadj->store_inputs(0, 6, "print(a)");

                nl::json uniq = nonadj->search("print*", true, false, 10, true);
                REQUIRE_EQ(uniq["status"], "ok");
                auto h = uniq["history"].get<short_history_type>();
                REQUIRE_EQ(h.size(), std::size_t(3));
                REQUIRE_EQ(std::get<1>(h[0]), 4);
                REQUIRE_EQ(std::get<2>(h[0]), "print(36)");
                REQUIRE_EQ(std::get<1>(h[1]), 5);
                REQUIRE_EQ(std::get<2>(h[1]), "print(b)");
                REQUIRE_EQ(std::get<1>(h[2]), 6);
                REQUIRE_EQ(std::get<2>(h[2]), "print(a)");

                // Deduplication happens before limiting to n most recent entries
                history_manager_ptr dup_tail = xeus::make_in_memory_history_manager();
                dup_tail->store_inputs(0, 1, "print(1)");
                dup_tail->store_inputs(0, 2, "print(2)");
                dup_tail->store_inputs(0, 3, "print(2)");
                dup_tail->store_inputs(0, 4, "print(2)");

                nl::json limited = dup_tail->search("print*", true, false, 2, true);
                REQUIRE_EQ(limited["status"], "ok");
                auto hl = limited["history"].get<short_history_type>();
                REQUIRE_EQ(hl.size(), std::size_t(2));
                REQUIRE_EQ(std::get<1>(hl[0]), 1);
                REQUIRE_EQ(std::get<2>(hl[0]), "print(1)");
                REQUIRE_EQ(std::get<1>(hl[1]), 4);
                REQUIRE_EQ(std::get<2>(hl[1]), "print(2)");

                nl::json limited_one = dup_tail->search("print*", true, false, 1, true);
                REQUIRE_EQ(limited_one["status"], "ok");
                auto hl1 = limited_one["history"].get<short_history_type>();
                REQUIRE_EQ(hl1.size(), std::size_t(1));
                REQUIRE_EQ(std::get<1>(hl1[0]), 4);
                REQUIRE_EQ(std::get<2>(hl1[0]), "print(2)");

                nl::json zero = nonadj->search("print*", true, false, 0, true);
                REQUIRE_EQ(zero["status"], "ok");
                REQUIRE_EQ(zero["history"].get<short_history_type>().size(), std::size_t(0));
            }

            SUBCASE("unique with output and multiple sessions")
            {
                history_manager_ptr out = xeus::make_in_memory_history_manager();
                out->store_inputs(0, 1, "x", "1");
                out->store_inputs(0, 2, "y", "2");
                out->store_inputs(1, 1, "x", "3");

                nl::json uniq = out->search("*", true, true, 10, true);
                REQUIRE_EQ(uniq["status"], "ok");
                auto h = uniq["history"].get<history_type>();
                REQUIRE_EQ(h.size(), std::size_t(2));
                REQUIRE_EQ(std::get<0>(h[0]), 0);
                REQUIRE_EQ(std::get<1>(h[0]), 2);
                REQUIRE_EQ(std::get<2>(h[0]).first, "y");
                REQUIRE_EQ(std::get<2>(h[0]).second, "2");
                REQUIRE_EQ(std::get<0>(h[1]), 1);
                REQUIRE_EQ(std::get<1>(h[1]), 1);
                REQUIRE_EQ(std::get<2>(h[1]).first, "x");
                REQUIRE_EQ(std::get<2>(h[1]).second, "3");
            }
        }

        TEST_CASE("process_request")
        {
            history_manager_ptr hist = xeus::make_in_memory_history_manager();
            hist->store_inputs(0, 1, "6*7");
            hist->store_inputs(0, 2, "6*7");
            hist->store_inputs(0, 3, "6*7");

            nl::json tail = hist->process_request({
                { "hist_access_type", "tail" },
                { "n", 3 },
                { "raw", true },
                { "output", false }
            });
            REQUIRE_EQ(tail["status"], "ok");
            auto tail_hist = tail["history"].get<short_history_type>();
            REQUIRE_EQ(tail_hist.size(), std::size_t(3));
            int session = std::get<0>(tail_hist[0]);
            int start = std::get<1>(tail_hist[0]);

            nl::json range = hist->process_request({
                { "hist_access_type", "range" },
                { "session", session },
                { "start", start },
                { "stop", start + 1 },
                { "raw", true },
                { "output", false }
            });
            REQUIRE_EQ(range["status"], "ok");
            auto range_hist = range["history"].get<short_history_type>();
            REQUIRE_EQ(range_hist.size(), std::size_t(1));
            REQUIRE_EQ(std::get<0>(range_hist[0]), session);
            REQUIRE_EQ(std::get<1>(range_hist[0]), start);

            nl::json search = hist->process_request({
                { "hist_access_type", "search" },
                { "pattern", "6*7" },
                { "raw", true },
                { "output", false },
                { "unique", true }
            });
            REQUIRE_EQ(search["status"], "ok");
            auto search_hist = search["history"].get<short_history_type>();
            REQUIRE_EQ(search_hist.size(), std::size_t(1));
            REQUIRE_EQ(std::get<1>(search_hist[0]), 3);
            REQUIRE_EQ(std::get<2>(search_hist[0]), "6*7");
        }
    }
}

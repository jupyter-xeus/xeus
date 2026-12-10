/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include <algorithm>
#include <iterator>
#include <regex>
#include <stdexcept>
#include <string>
#include <unordered_set>

#include "xeus/xjson.hpp"

#include "xin_memory_history_manager.hpp"

namespace nl = nlohmann;

namespace xeus
{
    xin_memory_history_manager::xin_memory_history_manager()
    {
    }

    xin_memory_history_manager::~xin_memory_history_manager()
    {
    }

    void xin_memory_history_manager::configure_impl()
    {
    }

    void xin_memory_history_manager::store_inputs_impl(int session,
                                                       int line_num,
                                                       const std::string& input,
                                                       const std::string& output)
    {
        m_history.push_back({ session, line_num, { input, output }});
    }

    xin_memory_history_manager::short_entry make_short_entry(const xin_memory_history_manager::entry& in)
    {
        xin_memory_history_manager::short_entry res = { std::get<0>(in), std::get<1>(in), std::get<2>(in).first };
        return res;
    }

    const std::string& entry_input(const xin_memory_history_manager::entry& item)
    {
        return std::get<2>(item).first;
    }

    const std::string& entry_input(const xin_memory_history_manager::short_entry& item)
    {
        return std::get<2>(item);
    }

    template <class InputIt, class OutputIt, class Predicate, class Operation>
    OutputIt transform_if(InputIt first, InputIt last, OutputIt d_first,
                          Predicate pred, Operation op)
    {
        while (first != last)
        {
            if (pred(*first))
            {
                *d_first++ = op(*first);
            }
            ++first;
        }
        return d_first;
    }

    nl::json xin_memory_history_manager::get_tail_impl(int n, bool /*raw*/, bool output) const
    {
        nl::json reply;

        int count = std::min(n, static_cast<int>(m_history.size()));

        if (output)
        {
            history_type history;
            std::copy(m_history.rbegin(), 
                      std::next(m_history.rbegin(), count),
                      std::front_inserter(history));

            reply["history"] = history;
        }
        else
        {
            short_history_type history;
            std::transform(m_history.rbegin(),
                           std::next(m_history.rbegin(), count),
                           std::front_inserter(history),
                           make_short_entry);
            reply["history"] = history;
        }

        reply["status"] = "ok";
        return reply;
    }

    nl::json xin_memory_history_manager::get_range_impl(int session,
                                                        int start,
                                                        int stop,
                                                        bool /*raw*/,
                                                        bool output) const
    {
        nl::json reply;

        if (start > stop)
        {
            reply["status"] = "error";
            reply["ename"] = "history_request_error";
            reply["evalue"] = "get_range: start is greater than stop";

            return reply;
        }

        auto in_range = [session, start, stop](const entry& item)
        {
            return std::get<0>(item) == session
                && std::get<1>(item) >= start
                && std::get<1>(item) < stop;
        };

        if (output)
        {
            history_type history;
            std::copy_if(m_history.cbegin(), m_history.cend(), std::back_inserter(history), in_range);
            reply["history"] = history;
        }
        else
        {
            short_history_type history;
            transform_if(m_history.cbegin(),
                         m_history.cend(),
                         std::back_inserter(history),
                         in_range,
                         make_short_entry);
            reply["history"] = history;
        }

        reply["status"] = "ok";

        return reply;
    }

    template <class H>
    void clean_history(H& history, int n, bool unique)
    {
        if (unique)
        {
            std::unordered_set<std::string> seen;
            auto it = history.end();
            while (it != history.begin())
            {
                --it;
                if (!seen.insert(entry_input(*it)).second)
                {
                    it = history.erase(it);
                }
            }
        }

        int keep = std::max(0, n);
        int nb_erase = static_cast<int>(history.size()) - keep;
        if (nb_erase > 0)
        {
            history.erase(history.begin(), std::next(history.begin(), nb_erase));
        }
    }

    nl::json xin_memory_history_manager::search_impl(const std::string& pattern,
                                                     bool /*raw*/,
                                                     bool output,
                                                     int n,
                                                     bool unique) const
    {
        nl::json reply;

        // Sanitize the pattern from special regex characters
        std::regex special_chars(R"([-[\]{}()+.,\^$|#\s])");
        std::string sanitized = std::regex_replace(pattern, special_chars, R"(\$&)");

        // Turn the glob pattern into regex (simple version)
        std::string regex_pattern = std::regex_replace(std::regex_replace(sanitized, std::regex("\\?"), "."), std::regex("\\*"), ".*");

        std::regex regex(regex_pattern);
        std::cmatch m;

        auto regex_lambda = [&m, &regex](const auto& item) { return std::regex_search(std::get<2>(item).first.c_str(), m, regex); };
        if (output)
        {
            history_type history;
            std::copy_if(m_history.cbegin(), m_history.cend(), std::back_inserter(history), regex_lambda);
            clean_history(history, n, unique);
            reply["history"] = history;
        }
        else
        {
            short_history_type history;
            transform_if(m_history.cbegin(),
                         m_history.cend(), 
                         std::back_inserter(history),
                         regex_lambda,
                         make_short_entry);
            clean_history(history, n, unique);
            reply["history"] = history;
        }

        reply["status"] = "ok";

        return reply;
    }
}

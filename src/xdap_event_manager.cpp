/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include "xeus/xdap_event_manager.hpp"

using namespace std::placeholders;

namespace xeus
{
    xdap_event_manager::xdap_event_manager()
        : m_event_parent_header(nl::json::object())
    {
        register_event_handler("continued", std::bind(&xdap_event_manager::continued_event, this, _1));
        register_event_handler("stopped", std::bind(&xdap_event_manager::stopped_event, this, _1));
    }

    void xdap_event_manager::register_event_handler(const std::string& event,
                                                    event_handler_t handler)
    {
        m_event_handler[event] = std::move(handler);
    }

    void xdap_event_manager::register_request_forwarder(request_forwarder_t func)
    {
        m_forwarder = std::move(func);
    }

    void xdap_event_manager::set_parent_header(nl::json header)
    {
        std::lock_guard<std::mutex> lock(m_parent_mutex);
        m_event_parent_header = header;
    }

    nl::json xdap_event_manager::get_parent_header() const
    {
        std::lock_guard<std::mutex> lock(m_parent_mutex);
        nl::json res = m_event_parent_header;
        return res;
    }

    std::set<int> xdap_event_manager::get_stopped_threads() const
    {
        std::lock_guard<std::mutex> lock(m_stopped_mutex);
        std::set<int> res = m_stopped_threads;
        return res;
    }

    void xdap_event_manager::post_event(nl::json event)
    {
        post_event_impl(std::move(event), get_parent_header());
    }

    void xdap_event_manager::handle_event(const nl::json& message, const nl::json& parent_header)
    {
        nl::json new_message = message;
        if (message["type"] == "event" && message["event"] == "stopped" && message["body"]["allThreadsStopped"])
        {
            int seq = message["seq"].get<int>() + 1;
            nl::json req = {
                {"seq", seq},
                {"type", "request"},
                {"command", "threads"}
            };
            nl::json rep = m_forwarder(req);
            // NOTE: "threadList" is a non-standard field (not part of the DAP spec).
            // It is used internally to pass the IDs of stopped threads to the handler.
            new_message["body"]["threadList"] = nl::json::array();
            for (auto& th: rep["body"]["threads"])
            {
                new_message["body"]["threadList"].push_back(th["id"]);
            }
        }

        std::string event = new_message["event"];
        auto it = m_event_handler.find(event);
        if (it != m_event_handler.end())
        {
            (it->second)(new_message);
        }

        // NOTE: we do not publish new_message because it is
        // potentially not compliant with the DAP specification.
        publish_event(message, parent_header);
    }

    void xdap_event_manager::clear()
    {
        set_parent_header(nl::json::object());
        std::lock_guard<std::mutex> lock(m_stopped_mutex);
        m_stopped_threads.clear();
    }

    void xdap_event_manager::continued_event(const nl::json& message)
    {
        std::lock_guard<std::mutex> lock(m_stopped_mutex);
        if (message["body"]["allThreadsContinued"])
        {
            m_stopped_threads.clear();
        }
        else
        {
            int id = message["body"]["threadId"];
            m_stopped_threads.erase(id);
        }
    }

    void xdap_event_manager::stopped_event(const nl::json& message)
    {
        std::lock_guard<std::mutex> lock(m_stopped_mutex);
        if (message["body"]["allThreadsStopped"])
        {
            for (auto& id: message["body"]["threadList"])
            {
                m_stopped_threads.insert(id.get<int>());
            }
        }
        else
        {
            int id = message["body"]["threadId"];
            m_stopped_threads.insert(id);
        }
    }
}


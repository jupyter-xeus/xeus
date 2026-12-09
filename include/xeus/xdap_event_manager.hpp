/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#ifndef XEUS_DAP_EVENT_MANAGER_HPP
#define XEUS_DAP_EVENT_MANAGER_HPP

#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "xeus/xeus.hpp"
#include "xeus/xjson.hpp"

namespace nl = nlohmann;

namespace xeus
{
    class XEUS_API xdap_event_manager
    {
    public:

        virtual ~xdap_event_manager() = default;

        xdap_event_manager(const xdap_event_manager&) = delete;
        xdap_event_manager& operator=(const xdap_event_manager&) = delete;

        xdap_event_manager(xdap_event_manager&&) = delete;
        xdap_event_manager& operator=(xdap_event_manager&&) = delete;

        /**
         * The following methods are called by the thread controlling
         * the debugger.
         */
        using event_handler_t = std::function<void (const nl::json&)>;
        void register_event_handler(const std::string& event,
                                    event_handler_t handler);

        using request_forwarder_t = std::function<nl::json (const nl::json&)>;
        void register_request_forwarder(request_forwarder_t func);

        void set_parent_header(nl::json header);
        nl::json get_parent_header() const;

        std::set<int> get_stopped_threads() const;

        /**
         * The following method can be called by any thread executing
         * code and tracked by the debugger.
         */
        void post_event(nl::json event);

    protected:

        xdap_event_manager();

        void handle_event(const nl::json& message, const nl::json& parent_header);
        void clear();

    private:

        virtual void post_event_impl(nl::json event, nl::json parent_header) = 0;
        virtual void publish_event(nl::json message, nl::json parent_header) = 0;

        void continued_event(const nl::json& message);
        void stopped_event(const nl::json& message);

        using event_handler_map_t = std::map<std::string, event_handler_t>;
        event_handler_map_t m_event_handler;

        request_forwarder_t m_forwarder;

        nl::json m_event_parent_header;
        mutable std::mutex m_parent_mutex;

        std::set<int> m_stopped_threads;
        mutable std::mutex m_stopped_mutex;
    };
}

#endif


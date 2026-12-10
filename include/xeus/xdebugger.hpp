/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#ifndef XEUS_DEBUGGER_HPP
#define XEUS_DEBUGGER_HPP

#include <map>
#include <string>
#include <vector>

#include "xeus/xeus.hpp"
#include "xeus/xeus_context.hpp"
#include "xeus/xjson.hpp"
#include "xeus/xkernel_configuration.hpp"
#include "xeus/xcontrol_messenger.hpp"
#include "xeus/xdap_event_manager.hpp"

namespace nl = nlohmann;

namespace xeus
{
    struct XEUS_API xdebugger_info
    {
        std::size_t m_hash_seed;
        std::string m_tmp_file_prefix;
        std::string m_tmp_file_suffix;
        bool m_rich_rendering;
        std::vector<std::string> m_exception_paths;
        bool m_copy_to_globals;

        xdebugger_info(std::size_t hash_seed,
                       const std::string& tmp_file_prefix,
                       const std::string& tmp_file_suffix,
                       bool rich_rendering = false,
                       std::vector<std::string> exception_paths = {},
                       bool copy_to_globals = false);
    };

    class XEUS_API xdebugger
    {
    public:

        virtual ~xdebugger();

        xdebugger(const xdebugger&) = delete;
        xdebugger& operator=(const xdebugger&) = delete;

        xdebugger(xdebugger&&) = delete;
        xdebugger& operator=(xdebugger&&) = delete;

        void register_control_messenger(xcontrol_messenger& messenger);

        nl::json process_request(const nl::json& header,
                                 const nl::json& message);

        void post_event(nl::json event);

    protected:

        xdebugger();

        xcontrol_messenger& get_control_messenger();

        using request_handler_t = std::function<nl::json (const nl::json&)>;
        void register_request_handler(const std::string& command,
                                      const request_handler_t& handler,
                                      bool require_started);

        void register_event_manager(xdap_event_manager& mgr);

    private:

        nl::json debug_info_request(const nl::json& message);
        nl::json dump_cell_request(const nl::json& message);
        nl::json set_breakpoints_request(const nl::json& message);
        nl::json source_request(const nl::json& message);
        nl::json stack_trace_request(const nl::json& message);
        nl::json variables_request(const nl::json& message);

        virtual bool start() = 0;
        virtual void stop() = 0;

        virtual xdebugger_info get_debugger_info() const = 0;
        virtual std::string get_cell_temporary_file(const std::string& code) const = 0;
        virtual nl::json forward_request(const nl::json& message) = 0;

        xdap_event_manager* p_event_manager;
        xcontrol_messenger* p_messenger;

        using request_handler_map_t = std::map<std::string, request_handler_t>;
        request_handler_map_t m_started_handler;
        request_handler_map_t m_request_handler;

        using breakpoint_list_t = std::map<std::string, std::vector<nl::json>>;
        breakpoint_list_t m_breakpoint_list;

        bool m_is_started;
    };

    XEUS_API
    std::unique_ptr<xdebugger> make_null_debugger(xcontext& context,
                                                  const xkernel_configuration& kernel_configuration,
                                                  const std::string& user_name,
                                                  const std::string& session_id,
                                                  const nl::json& debugger_config);

}

#endif


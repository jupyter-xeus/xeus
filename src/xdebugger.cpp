/***************************************************************************
* Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
* Copyright (c) 2016, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include <iostream>
#include <fstream>

#include "nlohmann/json.hpp"

#include "xeus/xdebugger.hpp"
#include "xeus/xsystem.hpp"

using namespace std::placeholders;

namespace xeus
{
    xdebugger_info::xdebugger_info(std::size_t hash_seed,
                                   const std::string& tmp_file_prefix,
                                   const std::string& tmp_file_suffix,
                                   bool rich_rendering,
                                   std::vector<std::string> exception_paths,
                                   bool copy_to_globals)
        : m_hash_seed(hash_seed)
        , m_tmp_file_prefix(tmp_file_prefix)
        , m_tmp_file_suffix(tmp_file_suffix)
        , m_rich_rendering(rich_rendering)
        , m_exception_paths(exception_paths)
        , m_copy_to_globals(copy_to_globals)
    {
    }

    xdebugger::xdebugger()
        : p_event_manager(nullptr)
        , p_messenger(nullptr)
        , m_is_started(false)
    {
        register_request_handler("debugInfo", std::bind(&xdebugger::debug_info_request, this, _1), false);
        register_request_handler("dumpCell", std::bind(&xdebugger::dump_cell_request, this, _1), true);
        register_request_handler("setBreakpoints", std::bind(&xdebugger::set_breakpoints_request, this, _1), true);
        register_request_handler("source", std::bind(&xdebugger::source_request, this, _1), true);
        register_request_handler("stackTrace", std::bind(&xdebugger::stack_trace_request, this, _1), true);
        register_request_handler("variables", std::bind(&xdebugger::variables_request, this, _1), true);

    }

    xdebugger::~xdebugger()
    {
        p_messenger = nullptr;
    }

    void xdebugger::register_control_messenger(xcontrol_messenger& messenger)
    {
        p_messenger = &messenger;
    }

    nl::json xdebugger::process_request(const nl::json& header, const nl::json& message)
    {
        nl::json reply = nl::json::object();
        p_event_manager->set_parent_header(header);

        if(message["command"] == "initialize")
        {
            if(m_is_started)
            {
                std::clog << "XDEBUGGER: the debugger has already started" << std::endl;
            }
            else
            {
                m_is_started = start();
                if (m_is_started)
                {
                    std::clog << "XDEBUGGER: the debugger has started" << std::endl;
                }
                else
                {
                    reply =
                    {
                        {"command", "initialize"},
                        {"request_seq", message["seq"]},
                        {"seq", 3},
                        {"success", false},
                        {"type", "response"}
                    };
                }
            }
        }

        auto it = m_request_handler.find(message["command"]);
        if (it != m_request_handler.end())
        {
            reply = (it->second)(message);
        }
        else if (m_is_started)
        {
            auto sit = m_started_handler.find(message["command"]);
            if (sit != m_started_handler.end())
            {
                reply = (sit->second)(message);
            }
            else
            {
                reply = forward_request(message);
            }
        }

        if (message["command"] == "disconnect")
        {
            stop();
            m_breakpoint_list.clear();
            m_is_started = false;
            std::clog << "XDEBUGGER: the debugger has stopped" << std::endl;
        }
        return reply;
    }

    void xdebugger::post_event(nl::json event)
    {
        p_event_manager->post_event(std::move(event));
    }

    xcontrol_messenger& xdebugger::get_control_messenger()
    {
        return *p_messenger;
    }

    void xdebugger::register_request_handler(const std::string& command,
                                                  const request_handler_t& handler,
                                                  bool require_started)
    {
        request_handler_map_t& m = require_started ? m_started_handler : m_request_handler;
        m[command] = handler;
    }

    void xdebugger::register_event_manager(xdap_event_manager& mgr)
    {
        p_event_manager = &mgr;
        p_event_manager->register_request_forwarder(std::bind(&xdebugger::forward_request, this, _1));
    }

    nl::json xdebugger::debug_info_request(const nl::json& message)
    {
        nl::json breakpoint_list = nl::json::array();

        if(m_is_started)
        {
            for(auto it = m_breakpoint_list.cbegin(); it != m_breakpoint_list.cend(); ++it)
            {
                breakpoint_list.push_back({{"source", it->first},
                                           {"breakpoints", it->second}});
            }
        }

        xdebugger_info info = get_debugger_info();
        nl::json reply = {
            {"type", "response"},
            {"request_seq", message["seq"]},
            {"success", true},
            {"command", message["command"]},
            {"body", {
                {"isStarted", m_is_started},
                {"hashMethod", "Murmur2"},
                {"hashSeed", info.m_hash_seed},
                {"tmpFilePrefix", info.m_tmp_file_prefix},
                {"tmpFileSuffix", info.m_tmp_file_suffix},
                {"breakpoints", breakpoint_list},
                {"stoppedThreads", p_event_manager->get_stopped_threads()},
                {"richRendering", info.m_rich_rendering},
                {"exceptionPaths", info.m_exception_paths},
                {"copyToGlobals", info.m_copy_to_globals}
            }}
        };
        return reply;
    }

    nl::json xdebugger::dump_cell_request(const nl::json& message)
    {
        std::string code;
        try
        {
            code = message["arguments"]["code"].get<std::string>();
        }
        catch(nl::json::type_error& e)
        {
            std::clog << e.what() << std::endl;
        }
        catch(...)
        {
            std::clog << "XDEBUGGER: Unknown issue" << std::endl;
        }

        std::string next_file_name = get_cell_temporary_file(code);
        std::clog << "XDEBUGGER: dumped " << next_file_name << std::endl;

        std::fstream fs(next_file_name, std::ios::in);
        if(!fs.is_open())
        {
            fs.clear();
            fs.open(next_file_name, std::ios::out);
            fs << code;
        }

        nl::json reply = {
            {"type", "response"},
            {"request_seq", message["seq"]},
            {"success", true},
            {"command", message["command"]},
            {"body", {
                {"sourcePath", next_file_name}
            }}
        };
        return reply;
    }

    nl::json xdebugger::set_breakpoints_request(const nl::json& message)
    {
        std::string source = message["arguments"]["source"]["path"].get<std::string>();
        m_breakpoint_list.erase(source);
        nl::json bp_json = message["arguments"]["breakpoints"];
        std::vector<nl::json> bp_list(bp_json.begin(), bp_json.end());
        m_breakpoint_list.insert(std::make_pair(std::move(source), std::move(bp_list)));
        nl::json breakpoint_reply = forward_request(message);
        return breakpoint_reply;
    }

    nl::json xdebugger::source_request(const nl::json& message)
    {
        std::string sourcePath;
        try
        {
            sourcePath = message["arguments"]["source"]["path"].get<std::string>();
        }
        catch(nl::json::type_error& e)
        {
            std::clog << e.what() << std::endl;
        }
        catch(...)
        {
            std::clog << "XDEBUGGER: Unknown issue" << std::endl;
        }

        std::ifstream ifs(sourcePath, std::ios::in);
        if(!ifs.is_open())
        {
            nl::json reply = {
                {"type", "response"},
                {"request_seq", message["seq"]},
                {"success", false},
                {"command", message["command"]},
                {"message", "source unavailable"},
                {"body", {{}}}
            };
            return reply;
        }

        std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

        nl::json reply = {
            {"type", "response"},
            {"request_seq", message["seq"]},
            {"success", true},
            {"command", message["command"]},
            {"body", {
                {"content", content}
            }}
        };
        return reply;
    }

    nl::json xdebugger::stack_trace_request(const nl::json& message)
    {
        nl::json reply = forward_request(message);
        size_t size = reply["body"]["stackFrames"].size();
        for(size_t i = 0; i < size; ++i)
        {
            if(reply["body"]["stackFrames"][i]["source"]["path"] == "<string>")
            {
                reply["body"]["stackFrames"].erase(i);
                break;
            }
        }
#ifdef WIN32
        size = reply["body"]["stackFrames"].size();
        for(size_t i = 0; i < size; ++i)
        {
            std::string path = reply["body"]["stackFrames"][i]["source"]["path"];
            std::replace(path.begin(), path.end(), '\\', '/');
            reply["body"]["stackFrames"][i]["source"]["path"] = path;
        }
#endif
        return reply;
    }

    nl::json xdebugger::variables_request(const nl::json& message)
    {
        nl::json reply = forward_request(message);
        auto start_it =  message["arguments"].find("start");
        auto count_it = message["arguments"].find("count");
        auto end_it = message["arguments"].end();
        using nl_int = long unsigned int;
        if(start_it != end_it || count_it != end_it)
        {
            nl_int start = start_it != end_it ? start_it->get<nl_int>() : 0;
            nl_int count = count_it != end_it ? count_it->get<nl_int>() : 0;
            if(start != 0 || count != 0)
            {
                nl_int end = count == 0 ? reply["body"]["variables"].size() : start + count;
                nl::json old_variables_list = reply["body"]["variables"];
                reply["body"].erase("variables");
                nl::json variables_list;
                for(nl_int i = start; i < end; ++i)
                {
                    variables_list.push_back(old_variables_list.at(i));
                }
                reply["body"]["variables"] = variables_list;
            }
        }
        return reply;
    }

    std::unique_ptr<xdebugger> make_null_debugger(xcontext&,
                                                  const xkernel_configuration&,
                                                  const std::string&,
                                                  const std::string&,
                                                  const nl::json&)
    {
        return nullptr;
    }
}


#include "include/server.hpp"
#include <iostream>
#include <boost/system/error_code.hpp>
#include "include/defaults.hpp"
#include "include/http.hpp"
#include "include/logger.hpp"
#include "include/config.hpp"
#include <print>
#include <format>
#include <nlohmann/json.hpp>
#include <utility>
#include <exception>
#include <boost/core/verbose_terminate_handler.hpp>

using boost::asio::ip::make_address;
using json = nlohmann::json;

static conf::config_opts CONFIG_OPTS = defaults::CONFIG.get_config_opts();

sv::server::server(const std::string &addr, int32_t port):
m_Addr(addr), m_Port(port), m_AsioCTX(1), m_Acceptor(m_AsioCTX, tcp::endpoint(
    make_address(addr), port)), m_Pool(CONFIG_OPTS.clients_capacity)
{
    LOG_INFO(std::format(
        "Created server with at address {} and port {}. Max connections: {}",
        addr, port, CONFIG_OPTS.clients_capacity
    ));
}

sv::server::server(const std::string &addr, int32_t port, rt::router router):
m_Router(router), m_Addr(addr), m_Port(port), m_Acceptor(m_AsioCTX, tcp::endpoint(
    make_address(addr), port)), m_Pool(CONFIG_OPTS.clients_capacity)
{
    LOG_INFO(std::format(
        "Created server with at address {} and port {}. Max connections: {}",
        addr, port, CONFIG_OPTS.clients_capacity
    ));
}

void sv::server::include_router(rt::router router)
{
    m_Router = router;
}

// Static
void sv::server::get(const std::string &path, rt::callback_handler &&handler)
{
    m_Router.register_handler(
        path, http::http_method::Get,
        std::forward<rt::callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering GET request at path: {}", path
    ));
}

void sv::server::post(const std::string &path, rt::callback_handler &&handler)
{
    m_Router.register_handler(
        path, http::http_method::Post,
        std::forward<rt::callback_handler>(handler)
    );
    LOG_INFO(std::format(
        "Registering POST request at path: {}", path
    ));
}

void sv::server::put(const std::string &path, rt::callback_handler &&handler)
{
    m_Router.register_handler(
        path, http::http_method::Put,
        std::forward<rt::callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering PUT request at path: {}", path
    ));
}

void sv::server::_delete(const std::string &path, rt::callback_handler &&handler)
{
    m_Router.register_handler(
        path, http::http_method::Delete,
        std::forward<rt::callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering DELETE request at path: {}", path
    ));
}

void sv::server::head(const std::string &path, rt::callback_handler &&handler)
{
    m_Router.register_handler(
        path, http::http_method::Head,
        std::forward<rt::callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering HEAD request at path: {}", path
    ));
}


// Dynamic
void sv::server::get(const std::string &path, rt::dynamic_callback_handler &&handler)
{
    m_Router.register_dynamic(
        path, http::http_method::Get,
        std::forward<rt::dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering dynamic GET request at path: {}", path
    ));
}

void sv::server::post(const std::string &path, rt::dynamic_callback_handler &&handler)
{
    m_Router.register_dynamic(
        path, http::http_method::Post,
        std::forward<rt::dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering dynamic POST request at path: {}", path
    ));
}

void sv::server::put(const std::string &path, rt::dynamic_callback_handler &&handler)
{
    m_Router.register_dynamic(
        path, http::http_method::Put,
        std::forward<rt::dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering dynamic PUT request at path: {}", path
    ));
}

void sv::server::_delete(const std::string &path, rt::dynamic_callback_handler &&handler)
{
    m_Router.register_dynamic(
        path, http::http_method::Delete,
        std::forward<rt::dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering dynamic DELETE request at path: {}", path
    ));
}

void sv::server::head(const std::string &path, rt::dynamic_callback_handler &&handler)
{
    m_Router.register_dynamic(
        path, http::http_method::Head,
        std::forward<rt::dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering dynamic HEAD request at path: {}", path
    ));
}


// Json
void sv::server::get(const std::string &path, rt::json_callback_handler &&handler)
{
    m_Router.register_json(
        path, http::http_method::Json_Get,
        std::forward<rt::json_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON GET request at path: {}", path
    ));
}

void sv::server::post(const std::string &path, rt::json_callback_handler &&handler)
{
    m_Router.register_json(
        path, http::http_method::Json_Post,
        std::forward<rt::json_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON POST request at path: {}", path
    ));
}

void sv::server::put(const std::string &path, rt::json_callback_handler &&handler)
{
    m_Router.register_json(
        path, http::http_method::Json_Put,
        std::forward<rt::json_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON PUT request at path: {}", path
    ));
}

void sv::server::_delete(const std::string &path, rt::json_callback_handler &&handler)
{
    m_Router.register_json(
        path, http::http_method::Json_Delete,
        std::forward<rt::json_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON DELETE request at path: {}", path
    ));
}

void sv::server::head(const std::string &path, rt::json_callback_handler &&handler)
{
    m_Router.register_json(
        path, http::http_method::Json_Head,
        std::forward<rt::json_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON HEAD request at path: {}", path
    ));
}

// Json Dynamic
void sv::server::get(const std::string &path, rt::json_dynamic_callback_handler &&handler)
{
    m_Router.register_json_dynamic(
        path, http::http_method::Json_Get,
        std::forward<rt::json_dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON Dynamic GET request at path: {}", path
    ));
}

void sv::server::post(const std::string &path, rt::json_dynamic_callback_handler &&handler)
{
    m_Router.register_json_dynamic(
        path, http::http_method::Json_Post,
        std::forward<rt::json_dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON Dynamic POST request at path: {}", path
    ));
}

void sv::server::put(const std::string &path, rt::json_dynamic_callback_handler &&handler)
{
    m_Router.register_json_dynamic(
        path, http::http_method::Json_Put,
        std::forward<rt::json_dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON Dynamic PUT request at path: {}", path
    ));
}

void sv::server::_delete(const std::string &path, rt::json_dynamic_callback_handler &&handler)
{
    m_Router.register_json_dynamic(
        path, http::http_method::Json_Delete,
        std::forward<rt::json_dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON Dynamic DELETE request at path: {}", path
    ));
}

void sv::server::head(const std::string &path, rt::json_dynamic_callback_handler &&handler)
{
    m_Router.register_json_dynamic(
        path, http::http_method::Json_Head,
        std::forward<rt::json_dynamic_callback_handler>(handler)
    );

    LOG_INFO(std::format(
        "Registering JSON Dynamic HEAD request at path: {}", path
    ));
}

void sv::server::run_sync()
{
    while (true)
    {
        auto socket = std::make_shared<tcp::socket>(m_AsioCTX);
        m_Acceptor.accept(*socket);

        LOG_INFO("Accepted new client");

        if (m_Pool.active_tasks_count() + 1 >= defaults::CLIENTS_MAX_CAPACITY)
        {
            LOG_ERROR("Thread pool capacity exceded. Closing connection.");
            socket->close();
        }

        m_Pool.add_task([this, socket = std::move(socket)]() {
            process_connection(std::move(socket));
        });
        LOG_INFO("Adding processing task to thread pool");
    }
}

boost::asio::awaitable<void> sv::server::run_async()
{
    auto executor = co_await boost::asio::this_coro::executor;
    while (true)
    {
        try
        {
            auto socket = std::make_shared<tcp::socket>(co_await m_Acceptor.async_accept(executor));
            LOG_INFO("Accepted new client");
            boost::asio::co_spawn(executor, [this, sock = std::move(socket)]() mutable -> boost::asio::awaitable<void>
            {
                co_await process_connection_async(sock);
            }, boost::asio::detached);
            LOG_INFO("Started coroutine of processing task");
        }
        catch (const std::exception &e)
        {
            LOG_INFO(std::format("Async accept error: {}", e.what()));
        }
    }
}

// Sync
void sv::server::process_connection(std::shared_ptr<tcp::socket> socket)
{
    http::response_builder<std::string> response;
    http::response_builder<json> j_response;
    try
    {
        boost::asio::streambuf buffer;
        while (true)
        {
            boost::system::error_code ec;
            boost::asio::read_until(*socket, buffer, "\r\n\r\n", ec);

            if (ec == boost::asio::error::eof)
            {
                LOG_INFO("Other host closed the connection, gracefully finishing the program...");
                socket->close();
                return;
            }

            if (ec)
                throw boost::system::system_error(ec);

            std::string data(
                boost::asio::buffers_begin(buffer.data()),
                boost::asio::buffers_end(buffer.data())
            );

            auto pos = data.find("\r\n\r\n");
            if (pos == std::string::npos)
            {
                LOG_ERROR("Could not parse invalid HTTP request.");
                throw std::runtime_error("Invalid HTTP request");
            }

            std::string header_part = data.substr(0, pos + 4);
            std::string body_part = data.substr(pos + 4);

            auto request = http::deserialize_request(header_part);

            std::size_t content_length = 0;
            auto it = request.m_Headers.find("Content-Length");
            if (it != request.m_Headers.end())
                content_length = std::stoul(it->second);

            std::string body = body_part;

            if (body.size() < content_length)
            {
                std::vector<char> tmp(content_length - body.size());
                boost::asio::read(*socket, boost::asio::buffer(tmp));
                body.append(tmp.data(), tmp.size());
            }

            request.m_Body = std::move(body);

            buffer.consume((pos + 4) + body.size());

            boost::smatch _match;
            auto handler_pair = m_Router.get_handler(request.m_Path, request.m_Method, _match);

            bool final_handler_called = false;

            std::function<void()> final_handler = [&]()
            {
                final_handler_called = true;

                if (handler_pair.first == 0)
                {
                    auto h = std::get<rt::callback_handler>(handler_pair.second);
                    h(request, response);
                }
                else if (handler_pair.first == 1)
                {
                    auto h = std::get<rt::dynamic_callback_handler>(handler_pair.second);
                    h(request, response, _match);
                }
                else if (handler_pair.first == 2)
                {
                    auto h = std::get<rt::json_callback_handler>(handler_pair.second);

                    auto j_body = json::parse(request.m_Body);

                    http::request<json> j_request{
                        request.m_Method,
                        request.m_Path,
                        request.m_HttpVersion,
                        request.m_Headers,
                        request.m_Params,
                        j_body
                    };

                    h(j_request, j_response);
                }
                else if (handler_pair.first == 3)
                {
                    auto h = std::get<rt::json_dynamic_callback_handler>(handler_pair.second);

                    auto j_body = json::parse(request.m_Body);

                    http::request<json> j_request{
                        request.m_Method,
                        request.m_Path,
                        request.m_HttpVersion,
                        request.m_Headers,
                        request.m_Params,
                        j_body
                    };

                    h(j_request, j_response, _match);
                }
            };

            size_t i = 0;

            std::function<void()> next = [&]()
            {
                if (i < m_Middlewares.size())
                {
                    LOG_INFO(std::format("Executing middleware #{}", i));

                    auto &mw = m_Middlewares[i++];
                    mw(request, response, next);

                    LOG_INFO("Middleware completed");
                }
                else
                {
                    LOG_INFO("Executing final_handler");
                    final_handler();
                    LOG_INFO("Final handler completed");
                }
            };

            next();

            const bool is_json_handler = handler_pair.first == 2 || handler_pair.first == 3;

            std::string response_payload;

            if (!final_handler_called)
            {
                response.set_header("Content-Length", std::to_string(response.get_body().size()));
                response.set_header("Connection", "keep-alive");

                response_payload = serialize_response(response);
            }
            else if (is_json_handler)
            {
                const std::string body = j_response.get_body().dump();

                j_response.set_header("Content-Length", std::to_string(body.size()));
                j_response.set_header("Connection", "keep-alive");

                response_payload = serialize_response(j_response);
            }
            else
            {
                response.set_header("Content-Length", std::to_string(response.get_body().size()));
                response.set_header("Connection", "keep-alive");

                response_payload = serialize_response(response);
            }

            boost::asio::write(*socket, boost::asio::buffer(response_payload));
            if (ec)
            {
                if (ec == boost::asio::error::connection_reset)
                    LOG_INFO("Client resetted the connection");
                else
                {
                    LOG_ERROR(std::format(
                        "Connection error occured: {}", ec.what()
                    ));
                }
            }

            auto it_conn = request.m_Headers.find("Connection");
            if (it_conn != request.m_Headers.end() && it_conn->second == "close")
            {
                LOG_INFO("Client closed the connection");
                break;
            }
        }
        socket->close();
    }
    catch (const std::exception &e)
    {
        LOG_INFO(std::format("Error occured: {}", e.what()));
    }
}

// Async
boost::asio::awaitable<void> sv::server::process_connection_async(std::shared_ptr<tcp::socket> socket)
{
    http::response_builder<std::string> response;
    http::response_builder<json> j_response;
    try
    {
        boost::asio::streambuf buffer;
        while (true)
        {
            response.reset();
            j_response.reset();

            boost::system::error_code ec;
            size_t n = co_await boost::asio::async_read_until(*socket, buffer, "\r\n\r\n", boost::asio::use_awaitable);

            std::string data(
                boost::asio::buffers_begin(buffer.data()),
                boost::asio::buffers_end(buffer.data())
            );

            auto pos = data.find("\r\n\r\n");
            if (pos == std::string::npos)
            {
                LOG_ERROR("Could not parse invalid HTTP request.");
                throw std::runtime_error("Invalid HTTP request");
            }

            std::string header_part = data.substr(0, pos + 4);
            std::string body_part = data.substr(pos + 4);

            LOG_INFO("1. Before deserialize_request");
            auto request = http::deserialize_request(header_part);
            LOG_INFO("2. After deserialize_request");

            const auto parse_json_body = [](const std::string& body) -> json
            {
                if (body.empty())
                    return json::object();

                return json::parse(body);
            };

            std::size_t content_length = 0;
            auto it = request.m_Headers.find("Content-Length");
            if (it != request.m_Headers.end())
                content_length = std::stoul(it->second);

            std::string body = body_part;

            if (body.size() < content_length)
            {
                std::vector<char> tmp(content_length - body.size());
                size_t n = co_await boost::asio::async_read(*socket, boost::asio::buffer(tmp), boost::asio::use_awaitable);
                body.append(tmp.data(), n);
            }

            request.m_Body = std::move(body);

            buffer.consume(buffer.size());

            LOG_INFO("3. Before get_handler");
            boost::smatch _match;
            auto handler_pair = m_Router.get_handler(request.m_Path, request.m_Method, _match);
            LOG_INFO("4. After get_handler");

            std::function<void()> final_handler = [&]()
            {
                if (handler_pair.first == 0)
                {
                    auto h = std::get<rt::callback_handler>(handler_pair.second);
                    h(request, response);
                }
                else if (handler_pair.first == 1)
                {
                    auto h = std::get<rt::dynamic_callback_handler>(handler_pair.second);
                    h(request, response, _match);
                }
                else if (handler_pair.first == 2)
                {
                    auto h = std::get<rt::json_callback_handler>(handler_pair.second);

                    auto j_body = parse_json_body(request.m_Body);

                    http::request<json> j_request{
                        request.m_Method,
                        request.m_Path,
                        request.m_HttpVersion,
                        request.m_Headers,
                        request.m_Params,
                        j_body
                    };

                    j_request.m_authContext = request.m_authContext;

                    h(j_request, j_response);
                }
                else if (handler_pair.first == 3)
                {
                    auto h = std::get<rt::json_dynamic_callback_handler>(handler_pair.second);

                    LOG_INFO("Before parse_json_body");
                    auto j_body = parse_json_body(request.m_Body);

                    http::request<json> j_request{
                        request.m_Method,
                        request.m_Path,
                        request.m_HttpVersion,
                        request.m_Headers,
                        request.m_Params,
                        j_body
                    };

                    j_request.m_authContext = request.m_authContext;

                    LOG_INFO("After parse_json_body");

                    h(j_request, j_response, _match);
                }
            };

            size_t i = 0;

            std::function<void()> next = [&]()
            {
                if (i < m_Middlewares.size())
                {
                    auto &mw = m_Middlewares[i++];
                    mw(request, response, next);
                }
                else
                {
                    final_handler();
                }
            };

            LOG_INFO("5. Before middleware");
            next();
            LOG_INFO("6. After middleware");

            const bool is_json_handler = handler_pair.first == 2 || handler_pair.first == 3;

            std::string response_payload;

            if (is_json_handler)
            {
                const std::string body = j_response.get_body().dump();

                j_response.set_header("Content-Length", std::to_string(body.size()));
                j_response.set_header("Connection", "keep-alive");

                response_payload = serialize_response(j_response);
                LOG_INFO("7. Before serialize_response");
            }
            else
            {
                response.set_header("Content-Length", std::to_string(response.get_body().size()));
                response.set_header("Connection", "keep-alive");

                response_payload = serialize_response(response);
            }

            co_await boost::asio::async_write(*socket, boost::asio::buffer(response_payload), boost::asio::use_awaitable);
            if (ec)
            {
                if (ec == boost::asio::error::connection_reset)
                {
                    LOG_INFO("Client resetted the connection");
                }
                else
                {
                    LOG_ERROR(std::format(
                        "Connection error occured: {}", ec.what()
                    ));
                }
            }

            auto it_conn = request.m_Headers.find("Connection");
            if (it_conn != request.m_Headers.end() && it_conn->second == "close")
            {
                LOG_INFO("Client closed the connection");
                break;
            }
        }
        socket->close();
    }
    catch (const std::exception &e)
    {
        LOG_ERROR(std::format("Error occured: {}", e.what()));
    }
}

void sv::server::start()
{
    LOG_INFO("Server is running at 127.0.0.1:8080");

    if (CONFIG_OPTS.server == conf::server_type::Sync)
    {
        run_sync();
    }
    else if (CONFIG_OPTS.server == conf::server_type::Async)
    {
        auto executor = m_AsioCTX.get_executor();
        boost::asio::co_spawn(executor,
            [this]() -> boost::asio::awaitable<void> { co_await run_async(); },
            [](std::exception_ptr ep)
            {
                if (!ep)
                    return;
                
                try 
                {
                    std::rethrow_exception(ep);
                } catch (const std::exception &e)
                {
                    LOG_ERROR(std::format("Coroutine exception: {}", e.what()));
                }
            }
        );
        
        std::set_terminate(boost::core::verbose_terminate_handler);
        m_AsioCTX.run();
    }
}

void sv::server::use(middleware_t &&mw)
{
    m_Middlewares.push_back(std::forward<middleware_t>(mw));
}

sv::server::~server()
{
    LOG_INFO("Terminating Server");
}

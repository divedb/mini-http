/**
 * @file handler.cpp
 * @brief HTTP request handler implementation
 */

#include "mini_http/server/handler.hpp"

#include <iostream>

namespace mini_http {
namespace server {

middleware logging_middleware() {
    return [](std::shared_ptr<net::session> sess, http::request req, request_handler next) {
        std::cout << "[LOG] "
                  << http::to_string(req.header().method()) << " "
                  << req.header().target()
                  << " from " << sess->remote_endpoint().address().to_string()
                  << "\n";
        next(sess, std::move(req));
    };
}

middleware server_header_middleware(std::string_view server_name) {
    std::string server(server_name);
    return [server](std::shared_ptr<net::session>, http::request req, request_handler next) {
        // Store the server name in the request for later use
        // This is a simple middleware that just passes through
        next(nullptr, std::move(req));
    };
}

request_handler not_found_handler() {
    return [](std::shared_ptr<net::session> sess, http::request) {
        sess->send_404();
    };
}

request_handler error_handler(http::status status, std::string_view message) {
    std::string msg(message);
    return [status, msg](std::shared_ptr<net::session> sess, http::request) {
        sess->send_text(status, msg);
    };
}

} // namespace server
} // namespace mini_http

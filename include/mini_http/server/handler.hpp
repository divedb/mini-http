/**
 * @file handler.hpp
 * @brief HTTP request handler interface
 */

#ifndef MINI_HTTP_SERVER_HANDLER_HPP
#define MINI_HTTP_SERVER_HANDLER_HPP

#include "../http/message.hpp"
#include "../net/session.hpp"

#include <functional>
#include <memory>

namespace mini_http {
namespace server {

/**
 * @brief Request handler function type
 */
using request_handler = std::function<void(
    std::shared_ptr<net::session>,
    http::request
)>;

/**
 * @brief Middleware function type
 *
 * Middleware can process requests before they reach the handler.
 * It should call next() to continue the chain.
 */
using middleware = std::function<void(
    std::shared_ptr<net::session>,
    http::request,
    request_handler next
)>;

/**
 * @brief Create a middleware that logs requests
 */
middleware logging_middleware();

/**
 * @brief Create a middleware that adds Server header
 */
middleware server_header_middleware(std::string_view server_name = "mini_http/0.1.0");

/**
 * @brief Create a not-found handler
 */
request_handler not_found_handler();

/**
 * @brief Create an error handler
 */
request_handler error_handler(http::status status, std::string_view message);

} // namespace server
} // namespace mini_http

#endif // MINI_HTTP_SERVER_HANDLER_HPP

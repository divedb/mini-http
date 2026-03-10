/**
 * @file mini_http.hpp
 * @brief Main header file for the mini_http library
 *
 * This is the single inclusion point for all mini_http components.
 * Include this header to get access to all public API.
 *
 * @example
 * #include <mini_http/mini_http.hpp>
 *
 * // Use library components
 * mini_http::http::request req;
 */

#ifndef MINI_HTTP_MINI_HTTP_HPP
#define MINI_HTTP_MINI_HTTP_HPP

// Core module
#include <mini_http/core/error.hpp>
#include <mini_http/core/error_category.hpp>
#include <mini_http/core/buffer.hpp>
#include <mini_http/core/string.hpp>
#include <mini_http/core/result.hpp>

// HTTP module
#include <mini_http/http/auth.hpp>
#include <mini_http/http/cache.hpp>
#include <mini_http/http/content_negotiation.hpp>
#include <mini_http/http/date.hpp>
#include <mini_http/http/method.hpp>
#include <mini_http/http/version.hpp>
#include <mini_http/http/status.hpp>
#include <mini_http/http/field.hpp>
#include <mini_http/http/fields.hpp>
#include <mini_http/http/header.hpp>
#include <mini_http/http/message.hpp>
#include <mini_http/http/parser.hpp>
#include <mini_http/http/serializer.hpp>
#include <mini_http/http/url.hpp>

// Network module
#include <mini_http/net/acceptor.hpp>
#include <mini_http/net/connection.hpp>
#include <mini_http/net/session.hpp>

// Server module
#include <mini_http/server/router.hpp>
#include <mini_http/server/handler.hpp>
#include <mini_http/server/server.hpp>

/**
 * @namespace mini_http
 * @brief Root namespace for the mini_http library
 */
namespace mini_http {

/**
 * @brief Library version information
 */
namespace version {
    constexpr int major = 0;
    constexpr int minor = 1;
    constexpr int patch = 0;
    constexpr const char* string = "0.1.0";
} // namespace version

/**
 * @brief Core utilities (error handling, buffers, string utilities)
 */
namespace core {
    // Will be populated in phase 2
} // namespace core

/**
 * @brief HTTP protocol types and parsing
 */
namespace http {
    // Will be populated in phase 3
} // namespace http

/**
 * @brief Network abstractions over Asio
 */
namespace net {
    // Will be populated in phase 6
} // namespace net

/**
 * @brief HTTP server framework
 */
namespace server {
    // Will be populated in phase 7
} // namespace server

} // namespace mini_http

#endif // MINI_HTTP_MINI_HTTP_HPP

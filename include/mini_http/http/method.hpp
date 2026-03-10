/**
 * @file method.hpp
 * @brief HTTP method definitions
 *
 * This file defines HTTP methods as specified in RFC 7231 and RFC 5789.
 */

#ifndef MINI_HTTP_HTTP_METHOD_HPP
#define MINI_HTTP_HTTP_METHOD_HPP

#include <string_view>

namespace mini_http {
namespace http {

/**
 * @brief HTTP request methods
 *
 * Methods as defined in:
 * - RFC 7231 Section 4: GET, HEAD, POST, PUT, DELETE, CONNECT, OPTIONS, TRACE
 * - RFC 5789: PATCH
 */
enum class method {
    /// HTTP GET - Retrieve resource
    get = 0,

    /// HTTP HEAD - Retrieve resource headers only
    head,

    /// HTTP POST - Submit data to resource
    post,

    /// HTTP PUT - Replace resource
    put,

    /// HTTP DELETE - Remove resource
    del,  // 'delete' is a reserved keyword

    /// HTTP CONNECT - Establish tunnel
    connect,

    /// HTTP OPTIONS - Describe resource options
    options,

    /// HTTP TRACE - Echo request
    trace,

    /// HTTP PATCH - Partial modification of resource
    patch
};

/**
 * @brief Convert method to string
 *
 * @param m The method to convert
 * @return String representation (uppercase)
 */
[[nodiscard]] std::string_view to_string(method m) noexcept;

/**
 * @brief Parse a string to method
 *
 * @param s String to parse (case-sensitive, should be uppercase)
 * @return The corresponding method, or empty optional if invalid
 */
[[nodiscard]] std::optional<method> parse_method(std::string_view s) noexcept;

/**
 * @brief Check if a method is known/supported
 *
 * @param m Method to check
 * @return true if the method is one of the standard methods
 */
[[nodiscard]] inline bool is_method_known(method m) noexcept {
    switch (m) {
        case method::get:
        case method::head:
        case method::post:
        case method::put:
        case method::del:
        case method::connect:
        case method::options:
        case method::trace:
        case method::patch:
            return true;
        default:
            return false;
    }
}

/**
 * @brief Check if a method typically has a request body
 *
 * @param m Method to check
 * @return true if requests with this method typically have a body
 */
[[nodiscard]] inline bool method_has_body(method m) noexcept {
    switch (m) {
        case method::post:
        case method::put:
        case method::patch:
            return true;
        default:
            return false;
    }
}

/**
 * @brief Check if a method is safe (should not have side effects)
 *
 * Safe methods: GET, HEAD, OPTIONS, TRACE
 *
 * @param m Method to check
 * @return true if the method is safe
 */
[[nodiscard]] inline bool is_method_safe(method m) noexcept {
    switch (m) {
        case method::get:
        case method::head:
        case method::options:
        case method::trace:
            return true;
        default:
            return false;
    }
}

/**
 * @brief Check if a method is idempotent
 *
 * Idempotent methods: GET, HEAD, PUT, DELETE, OPTIONS, TRACE
 * (Multiple identical requests have the same effect as a single request)
 *
 * @param m Method to check
 * @return true if the method is idempotent
 */
[[nodiscard]] inline bool is_method_idempotent(method m) noexcept {
    switch (m) {
        case method::get:
        case method::head:
        case method::put:
        case method::del:
        case method::options:
        case method::trace:
            return true;
        default:
            return false;
    }
}

/**
 * @brief Check if a method is cacheable
 *
 * Cacheable methods: GET, HEAD
 *
 * @param m Method to check
 * @return true if the method is cacheable
 */
[[nodiscard]] inline bool is_method_cacheable(method m) noexcept {
    return m == method::get || m == method::head;
}

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_METHOD_HPP

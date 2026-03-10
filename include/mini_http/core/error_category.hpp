/**
 * @file error_category.hpp
 * @brief Error category implementations for mini_http
 *
 * This file provides the error_category implementations that convert
 * error codes to human-readable messages.
 */

#ifndef MINI_HTTP_CORE_ERROR_CATEGORY_HPP
#define MINI_HTTP_CORE_ERROR_CATEGORY_HPP

#include "error.hpp"

#include <string>

namespace mini_http {
namespace error {
namespace detail {

/**
 * @brief Protocol error category implementation
 *
 * Handles errors related to HTTP protocol parsing and processing.
 */
class protocol_category_impl : public std::error_category {
public:
    /// Get the category name
    [[nodiscard]] const char* name() const noexcept override {
        return "mini_http.protocol";
    }

    /// Get the error message for a given error code
    [[nodiscard]] std::string message(int ev) const override {
        switch (static_cast<code>(ev)) {
            case code::bad_method:
                return "invalid HTTP method";
            case code::bad_version:
                return "invalid HTTP version";
            case code::bad_target:
                return "invalid request target";
            case code::bad_status:
                return "invalid status code";
            case code::bad_reason_phrase:
                return "invalid reason phrase";
            case code::bad_header_name:
                return "invalid header field name";
            case code::bad_header_value:
                return "invalid header field value";
            case code::bad_content_length:
                return "invalid Content-Length";
            case code::bad_transfer_encoding:
                return "invalid or unsupported Transfer-Encoding";
            case code::invalid_char:
                return "invalid character in protocol element";
            case code::unexpected_eof:
                return "unexpected end of input";
            case code::crlf_expected:
                return "expected CRLF";
            case code::missing_header:
                return "missing required header";
            case code::bad_chunk_size:
                return "invalid chunk size";
            case code::bad_chunk_extension:
                return "invalid chunk extension";
            case code::need_more:
                return "more data needed";
            case code::header_too_large:
                return "header section too large";
            case code::body_too_large:
                return "message body too large";
            case code::request_line_too_long:
                return "request line too long";
            case code::url_too_long:
                return "URL too long";
            case code::too_many_headers:
                return "too many headers";
            default:
                return "unknown protocol error";
        }
    }

    /// Compare with generic error conditions
    [[nodiscard]] std::error_condition default_error_condition(int ev) const noexcept override {
        return std::error_condition(ev, *this);
    }
};

/**
 * @brief Network error category implementation
 *
 * Handles errors related to network operations.
 */
class network_category_impl : public std::error_category {
public:
    /// Get the category name
    [[nodiscard]] const char* name() const noexcept override {
        return "mini_http.network";
    }

    /// Get the error message for a given error code
    [[nodiscard]] std::string message(int ev) const override {
        switch (static_cast<code>(ev)) {
            case code::connection_closed:
                return "connection closed by peer";
            case code::connection_reset:
                return "connection reset by peer";
            case code::timeout:
                return "operation timed out";
            case code::would_block:
                return "operation would block";
            case code::socket_error:
                return "socket error";
            case code::dns_error:
                return "DNS resolution failed";
            default:
                return "unknown network error";
        }
    }

    /// Compare with generic error conditions
    [[nodiscard]] std::error_condition default_error_condition(int ev) const noexcept override {
        return std::error_condition(ev, *this);
    }
};

/**
 * @brief File system error category implementation
 *
 * Handles errors related to file system operations.
 */
class file_category_impl : public std::error_category {
public:
    /// Get the category name
    [[nodiscard]] const char* name() const noexcept override {
        return "mini_http.file";
    }

    /// Get the error message for a given error code
    [[nodiscard]] std::string message(int ev) const override {
        switch (static_cast<code>(ev)) {
            case code::file_not_found:
                return "file not found";
            case code::permission_denied:
                return "permission denied";
            case code::is_directory:
                return "path is a directory";
            case code::file_too_large:
                return "file too large";
            case code::read_error:
                return "file read error";
            case code::write_error:
                return "file write error";
            case code::invalid_path:
                return "invalid file path";
            case code::path_traversal:
                return "directory traversal attempt detected";
            default:
                return "unknown file error";
        }
    }

    /// Compare with generic error conditions
    [[nodiscard]] std::error_condition default_error_condition(int ev) const noexcept override {
        return std::error_condition(ev, *this);
    }
};

/**
 * @brief General error category implementation
 *
 * Handles general errors that don't fit into other categories.
 */
class general_category_impl : public std::error_category {
public:
    /// Get the category name
    [[nodiscard]] const char* name() const noexcept override {
        return "mini_http.general";
    }

    /// Get the error message for a given error code
    [[nodiscard]] std::string message(int ev) const override {
        switch (static_cast<code>(ev)) {
            case code::route_not_found:
                return "no matching route found";
            case code::method_not_allowed:
                return "method not allowed";
            case code::unknown:
                return "unknown error";
            case code::invalid_argument:
                return "invalid argument";
            case code::operation_aborted:
                return "operation aborted";
            case code::not_supported:
                return "operation not supported";
            case code::resource_unavailable:
                return "resource temporarily unavailable";
            default:
                return "unknown error";
        }
    }

    /// Compare with generic error conditions
    [[nodiscard]] std::error_condition default_error_condition(int ev) const noexcept override {
        return std::error_condition(ev, *this);
    }
};

} // namespace detail
} // namespace error
} // namespace mini_http

#endif // MINI_HTTP_CORE_ERROR_CATEGORY_HPP

/**
 * @file error.hpp
 * @brief Error codes for the mini_http library
 *
 * This file defines error codes and error conditions for different
 * categories of errors that can occur in the library.
 */

#ifndef MINI_HTTP_CORE_ERROR_HPP
#define MINI_HTTP_CORE_ERROR_HPP

#include <system_error>

namespace mini_http {
namespace error {

/**
 * @brief Error codes for protocol parsing and processing
 *
 * These errors occur during HTTP message parsing and processing.
 */
enum class code {
    // === Protocol parsing errors (1-50) ===

    /// Invalid HTTP method
    bad_method = 1,

    /// Invalid HTTP version
    bad_version,

    /// Invalid request target / URI
    bad_target,

    /// Invalid status code
    bad_status,

    /// Invalid reason phrase
    bad_reason_phrase,

    /// Invalid header field name
    bad_header_name,

    /// Invalid header field value
    bad_header_value,

    /// Invalid or malformed Content-Length
    bad_content_length,

    /// Invalid or unsupported Transfer-Encoding
    bad_transfer_encoding,

    /// Invalid character in protocol element
    invalid_char,

    /// Unexpected end of input
    unexpected_eof,

    /// Expected CRLF but found something else
    crlf_expected,

    /// Missing required header
    missing_header,

    /// Invalid chunk size
    bad_chunk_size,

    /// Invalid chunk extension
    bad_chunk_extension,

    // === Parser state codes (51-60) ===

    /// More data needed to complete parsing
    need_more = 51,

    // === Size limit errors (61-70) ===

    /// Header section too large
    header_too_large = 61,

    /// Message body too large
    body_too_large,

    /// Request line too long
    request_line_too_long,

    /// URL too long
    url_too_long,

    /// Too many headers
    too_many_headers,

    // === Network errors (71-90) ===

    /// Connection closed by peer
    connection_closed = 71,

    /// Connection reset by peer
    connection_reset,

    /// Operation timed out
    timeout,

    /// Operation would block (for non-blocking mode)
    would_block,

    /// Socket error
    socket_error,

    /// DNS resolution failed
    dns_error,

    // === File system errors (91-110) ===

    /// File not found
    file_not_found = 91,

    /// Permission denied
    permission_denied,

    /// Path refers to a directory, expected file
    is_directory,

    /// File is too large
    file_too_large,

    /// File read error
    read_error,

    /// File write error
    write_error,

    /// Invalid file path
    invalid_path,

    /// Directory traversal attempt detected
    path_traversal,

    // === Routing errors (111-120) ===

    /// No matching route found
    route_not_found = 111,

    /// HTTP method not allowed for this route
    method_not_allowed,

    // === General errors (121-130) ===

    /// Unknown error
    unknown = 121,

    /// Invalid argument provided
    invalid_argument,

    /// Operation was aborted
    operation_aborted,

    /// Operation not supported
    not_supported,

    /// Resource temporarily unavailable
    resource_unavailable,
};

/**
 * @brief Get the protocol error category
 *
 * @return Reference to the protocol error category singleton
 */
const std::error_category& protocol_category() noexcept;

/**
 * @brief Get the network error category
 *
 * @return Reference to the network error category singleton
 */
const std::error_category& network_category() noexcept;

/**
 * @brief Get the file error category
 *
 * @return Reference to the file error category singleton
 */
const std::error_category& file_category() noexcept;

/**
 * @brief Get the general error category
 *
 * @return Reference to the general error category singleton
 */
const std::error_category& general_category() noexcept;

/**
 * @brief Determine which category an error code belongs to
 *
 * @param e The error code
 * @return Reference to the appropriate error category
 */
inline const std::error_category& get_category(code e) noexcept {
    const auto v = static_cast<int>(e);
    if (v >= 1 && v <= 70) {          // Protocol and size limit errors
        return protocol_category();
    } else if (v >= 71 && v <= 90) {  // Network errors
        return network_category();
    } else if (v >= 91 && v <= 110) { // File errors
        return file_category();
    } else {                          // General errors
        return general_category();
    }
}

/**
 * @brief Create an error_code from a mini_http error code
 *
 * @param e The error code
 * @return A std::error_code object
 */
inline std::error_code make_error_code(code e) noexcept {
    return std::error_code(static_cast<int>(e), get_category(e));
}

/**
 * @brief Create an error_condition from a mini_http error code
 *
 * @param e The error code
 * @return A std::error_condition object
 */
inline std::error_condition make_error_condition(code e) noexcept {
    return std::error_condition(static_cast<int>(e), get_category(e));
}

} // namespace error
} // namespace mini_http

// Enable implicit conversion to std::error_code
namespace std {

template<>
struct is_error_code_enum<mini_http::error::code> : true_type {};

} // namespace std

#endif // MINI_HTTP_CORE_ERROR_HPP

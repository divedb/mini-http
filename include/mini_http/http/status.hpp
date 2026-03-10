/**
 * @file status.hpp
 * @brief HTTP status code definitions
 *
 * This file defines HTTP status codes as specified in RFC 7231.
 */

#ifndef MINI_HTTP_HTTP_STATUS_HPP
#define MINI_HTTP_HTTP_STATUS_HPP

#include <cstdint>
#include <optional>
#include <string_view>

namespace mini_http {
namespace http {

/**
 * @brief HTTP status codes
 *
 * Status codes are grouped by their first digit:
 * - 1xx: Informational
 * - 2xx: Successful
 * - 3xx: Redirection
 * - 4xx: Client Error
 * - 5xx: Server Error
 */
enum class status : uint16_t {
    // === 1xx Informational ===
    /// Continue
    continue_ = 100,  // 'continue' is a reserved keyword

    /// Switching Protocols
    switching_protocols = 101,

    /// Processing (WebDAV)
    processing = 102,

    // === 2xx Successful ===
    /// OK
    ok = 200,

    /// Created
    created = 201,

    /// Accepted
    accepted = 202,

    /// Non-Authoritative Information
    non_authoritative_information = 203,

    /// No Content
    no_content = 204,

    /// Reset Content
    reset_content = 205,

    /// Partial Content
    partial_content = 206,

    /// Multi-Status (WebDAV)
    multi_status = 207,

    /// Already Reported (WebDAV)
    already_reported = 208,

    /// IM Used
    im_used = 226,

    // === 3xx Redirection ===
    /// Multiple Choices
    multiple_choices = 300,

    /// Moved Permanently
    moved_permanently = 301,

    /// Found (previously "Moved Temporarily")
    found = 302,

    /// See Other
    see_other = 303,

    /// Not Modified
    not_modified = 304,

    /// Use Proxy
    use_proxy = 305,

    /// Temporary Redirect
    temporary_redirect = 307,

    /// Permanent Redirect
    permanent_redirect = 308,

    // === 4xx Client Error ===
    /// Bad Request
    bad_request = 400,

    /// Unauthorized
    unauthorized = 401,

    /// Payment Required
    payment_required = 402,

    /// Forbidden
    forbidden = 403,

    /// Not Found
    not_found = 404,

    /// Method Not Allowed
    method_not_allowed = 405,

    /// Not Acceptable
    not_acceptable = 406,

    /// Proxy Authentication Required
    proxy_authentication_required = 407,

    /// Request Timeout
    request_timeout = 408,

    /// Conflict
    conflict = 409,

    /// Gone
    gone = 410,

    /// Length Required
    length_required = 411,

    /// Precondition Failed
    precondition_failed = 412,

    /// Payload Too Large
    payload_too_large = 413,

    /// URI Too Long
    uri_too_long = 414,

    /// Unsupported Media Type
    unsupported_media_type = 415,

    /// Range Not Satisfiable
    range_not_satisfiable = 416,

    /// Expectation Failed
    expectation_failed = 417,

    /// I'm a teapot
    im_a_teapot = 418,

    /// Misdirected Request
    misdirected_request = 421,

    /// Unprocessable Entity (WebDAV)
    unprocessable_entity = 422,

    /// Locked (WebDAV)
    locked = 423,

    /// Failed Dependency (WebDAV)
    failed_dependency = 424,

    /// Too Early
    too_early = 425,

    /// Upgrade Required
    upgrade_required = 426,

    /// Precondition Required
    precondition_required = 428,

    /// Too Many Requests
    too_many_requests = 429,

    /// Request Header Fields Too Large
    request_header_fields_too_large = 431,

    /// Unavailable For Legal Reasons
    unavailable_for_legal_reasons = 451,

    // === 5xx Server Error ===
    /// Internal Server Error
    internal_server_error = 500,

    /// Not Implemented
    not_implemented = 501,

    /// Bad Gateway
    bad_gateway = 502,

    /// Service Unavailable
    service_unavailable = 503,

    /// Gateway Timeout
    gateway_timeout = 504,

    /// HTTP Version Not Supported
    http_version_not_supported = 505,

    /// Variant Also Negotiates
    variant_also_negotiates = 506,

    /// Insufficient Storage (WebDAV)
    insufficient_storage = 507,

    /// Loop Detected (WebDAV)
    loop_detected = 508,

    /// Not Extended
    not_extended = 510,

    /// Network Authentication Required
    network_authentication_required = 511
};

/**
 * @brief Get the status class (first digit)
 *
 * @param s Status code
 * @return 1-5 for valid status codes, 0 for unknown
 */
[[nodiscard]] inline constexpr int status_class(status s) noexcept {
    const auto code = static_cast<int>(s);
    return code / 100;
}

/**
 * @brief Check if status is informational (1xx)
 */
[[nodiscard]] inline bool is_informational(status s) noexcept {
    return status_class(s) == 1;
}

/**
 * @brief Check if status is successful (2xx)
 */
[[nodiscard]] inline bool is_successful(status s) noexcept {
    return status_class(s) == 2;
}

/**
 * @brief Check if status is a redirection (3xx)
 */
[[nodiscard]] inline bool is_redirection(status s) noexcept {
    return status_class(s) == 3;
}

/**
 * @brief Check if status is a client error (4xx)
 */
[[nodiscard]] inline bool is_client_error(status s) noexcept {
    return status_class(s) == 4;
}

/**
 * @brief Check if status is a server error (5xx)
 */
[[nodiscard]] inline bool is_server_error(status s) noexcept {
    return status_class(s) == 5;
}

/**
 * @brief Check if status is an error (4xx or 5xx)
 */
[[nodiscard]] inline bool is_error(status s) noexcept {
    const auto c = status_class(s);
    return c == 4 || c == 5;
}

/**
 * @brief Convert status to integer
 *
 * @param s Status code
 * @return Integer status code
 */
[[nodiscard]] inline constexpr int to_int(status s) noexcept {
    return static_cast<int>(s);
}

/**
 * @brief Convert integer to status
 *
 * @param code Integer status code
 * @return Status enum value
 */
[[nodiscard]] status int_to_status(int code) noexcept;

/**
 * @brief Get the reason phrase for a status code
 *
 * Returns the standard reason phrase for well-known status codes.
 *
 * @param s Status code
 * @return Reason phrase (e.g., "OK" for 200)
 */
[[nodiscard]] std::string_view reason_phrase(status s) noexcept;

/**
 * @brief Get the reason phrase for a status code (integer overload)
 *
 * @param code Integer status code
 * @return Reason phrase, or empty if unknown
 */
[[nodiscard]] std::string_view reason_phrase(int code) noexcept;

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_STATUS_HPP

/**
 * @file field.hpp
 * @brief HTTP header field definitions
 *
 * This file defines standard HTTP header field names.
 */

#ifndef MINI_HTTP_HTTP_FIELD_HPP
#define MINI_HTTP_HTTP_FIELD_HPP

#include <string_view>

namespace mini_http {
namespace http {

/**
 * @brief Standard HTTP header fields
 *
 * Field names as defined in various RFCs.
 * Note: Header field names are case-insensitive.
 */
enum class field {
    // === General Headers (RFC 7230) ===
    cache_control,
    connection,
    content_length,
    content_type,
    date,
    pragma,
    trailer,
    transfer_encoding,
    upgrade,
    via,
    warning,

    // === Request Headers ===
    accept,
    accept_charset,
    accept_encoding,
    accept_language,
    authorization,
    cookie,
    expect,
    from,
    host,
    if_match,
    if_modified_since,
    if_none_match,
    if_range,
    if_unmodified_since,
    max_forwards,
    proxy_authorization,
    range,
    referer,
    te,
    user_agent,

    // === Response Headers ===
    accept_ranges,
    age,
    etag,
    location,
    proxy_authenticate,
    retry_after,
    server,
    set_cookie,
    vary,
    www_authenticate,

    // === Entity Headers ===
    allow,
    content_disposition,
    content_encoding,
    content_language,
    content_location,
    content_range,
    expires,
    last_modified,

    // === Custom/Extension Headers ===
    x_forwarded_for,
    x_forwarded_proto,
    x_real_ip,
    x_request_id,

    // === Unknown/custom field ===
    unknown
};

/**
 * @brief Convert field to string (standard name)
 *
 * @param f The field to convert
 * @return Standard header name (e.g., "Content-Type")
 */
[[nodiscard]] std::string_view to_string(field f) noexcept;

/**
 * @brief Parse a header name to field enum
 *
 * Performs case-insensitive matching.
 *
 * @param name Header name
 * @return Corresponding field, or field::unknown if not recognized
 */
[[nodiscard]] field parse_field(std::string_view name) noexcept;

/**
 * @brief Check if a field is a standard field
 *
 * @param f Field to check
 * @return true if this is a recognized standard field
 */
[[nodiscard]] inline bool is_standard_field(field f) noexcept {
    return f != field::unknown;
}

/**
 * @brief Get the string representation of a field (for serialization)
 *
 * This is an alias for to_string() for convenience.
 *
 * @param f The field
 * @return Header name string
 */
[[nodiscard]] inline std::string_view field_name(field f) noexcept {
    return to_string(f);
}

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_FIELD_HPP

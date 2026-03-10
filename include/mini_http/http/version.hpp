/**
 * @file version.hpp
 * @brief HTTP version definitions
 *
 * This file defines HTTP protocol versions.
 */

#ifndef MINI_HTTP_HTTP_VERSION_HPP
#define MINI_HTTP_HTTP_VERSION_HPP

#include <cstdint>
#include <optional>
#include <string_view>

namespace mini_http {
namespace http {

/**
 * @brief HTTP protocol version
 *
 * This library primarily targets HTTP/1.0, but includes HTTP/1.1
 * for compatibility with common responses.
 */
enum class version : uint8_t {
    /// Unknown or invalid version
    unknown = 0,

    /// HTTP/1.0 (RFC 1945)
    http_1_0 = 10,

    /// HTTP/1.1 (RFC 7230)
    http_1_1 = 11
};

/**
 * @brief Convert version to string
 *
 * Returns the HTTP-version string as it appears in requests/responses.
 *
 * @param v The version to convert
 * @return String like "HTTP/1.0" or "HTTP/1.1"
 */
[[nodiscard]] std::string_view to_string(version v) noexcept;

/**
 * @brief Parse HTTP version string
 *
 * Parses strings like "HTTP/1.0" or "HTTP/1.1".
 *
 * @param s String to parse
 * @return The corresponding version, or unknown if invalid
 */
[[nodiscard]] version parse_version(std::string_view s) noexcept;

/**
 * @brief Get the major version number
 *
 * @param v The version
 * @return Major version (e.g., 1 for HTTP/1.0)
 */
[[nodiscard]] inline constexpr int version_major(version v) noexcept {
    return static_cast<int>(v) / 10;
}

/**
 * @brief Get the minor version number
 *
 * @param v The version
 * @return Minor version (e.g., 0 for HTTP/1.0)
 */
[[nodiscard]] inline constexpr int version_minor(version v) noexcept {
    return static_cast<int>(v) % 10;
}

/**
 * @brief Check if version is HTTP/1.x
 *
 * @param v The version
 * @return true if major version is 1
 */
[[nodiscard]] inline bool is_http_1(version v) noexcept {
    return version_major(v) == 1;
}

/**
 * @brief Check if version supports persistent connections by default
 *
 * HTTP/1.1 supports keep-alive by default, HTTP/1.0 does not.
 *
 * @param v The version
 * @return true if persistent connections are default
 */
[[nodiscard]] inline bool supports_keep_alive_by_default(version v) noexcept {
    return v == version::http_1_1;
}

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_VERSION_HPP

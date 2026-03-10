/**
 * @file auth.hpp
 * @brief HTTP Authentication (RFC 1945 Section 11 - Basic Authentication)
 *
 * This file provides HTTP Basic Authentication support:
 * - Base64 encoding/decoding (RFC 4648)
 * - Authorization header parsing
 * - WWW-Authenticate header generation
 * - Credentials handling
 */

#ifndef MINI_HTTP_HTTP_AUTH_HPP
#define MINI_HTTP_HTTP_AUTH_HPP

#include "../core/result.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace mini_http {
namespace http {

// ============================================================================
// Base64 Encoding/Decoding
// ============================================================================

/**
 * @brief Encode data to Base64
 *
 * @param data Input data to encode
 * @return Base64 encoded string
 */
[[nodiscard]] std::string base64_encode(std::string_view data);

/**
 * @brief Encode binary data to Base64
 *
 * @param data Pointer to data
 * @param size Size of data in bytes
 * @return Base64 encoded string
 */
[[nodiscard]] std::string base64_encode(const void* data, std::size_t size);

/**
 * @brief Decode a Base64 string
 *
 * @param encoded Base64 encoded string
 * @return Decoded data, or error if invalid
 */
[[nodiscard]] Result<std::string> base64_decode(std::string_view encoded);

/**
 * @brief Decode a Base64 string (throws on error)
 *
 * @param encoded Base64 encoded string
 * @return Decoded data
 * @throws std::runtime_error if decoding fails
 */
[[nodiscard]] std::string base64_decode_throw(std::string_view encoded);

/**
 * @brief Try to decode a Base64 string
 *
 * @param encoded Base64 encoded string
 * @return Decoded data, or nullopt if invalid
 */
[[nodiscard]] std::optional<std::string> try_base64_decode(std::string_view encoded) noexcept;

/**
 * @brief Check if a string is valid Base64
 *
 * @param str String to check
 * @return true if valid Base64
 */
[[nodiscard]] bool is_valid_base64(std::string_view str) noexcept;

// ============================================================================
// Basic Authentication Credentials
// ============================================================================

/**
 * @brief Basic authentication credentials
 */
struct basic_credentials {
    std::string username;
    std::string password;

    /**
     * @brief Check if credentials are empty
     */
    [[nodiscard]] bool empty() const noexcept {
        return username.empty() && password.empty();
    }

    /**
     * @brief Check if credentials are valid (non-empty username)
     */
    [[nodiscard]] bool valid() const noexcept {
        return !username.empty();
    }

    /**
     * @brief Get as "username:password" format
     */
    [[nodiscard]] std::string to_string() const {
        return username + ":" + password;
    }
};

/**
 * @brief Compare credentials for equality
 */
inline bool operator==(const basic_credentials& a, const basic_credentials& b) {
    return a.username == b.username && a.password == b.password;
}

inline bool operator!=(const basic_credentials& a, const basic_credentials& b) {
    return !(a == b);
}

// ============================================================================
// Authorization Header Parsing
// ============================================================================

/**
 * @brief Authorization scheme
 */
enum class auth_scheme {
    none,       ///< No authorization
    basic,      ///< Basic authentication
    bearer,     ///< Bearer token (RFC 6750)
    digest,     ///< Digest authentication (RFC 7616)
    other       ///< Other/unknown scheme
};

/**
 * @brief Parse authorization scheme from header value
 *
 * @param header_value Authorization header value
 * @return The authentication scheme
 */
[[nodiscard]] auth_scheme parse_auth_scheme(std::string_view header_value) noexcept;

/**
 * @brief Parse Basic Authorization header
 *
 * Expects format: "Basic <base64(username:password)>"
 *
 * @param header_value Authorization header value
 * @return Parsed credentials, or error if invalid
 */
[[nodiscard]] Result<basic_credentials> parse_basic_auth(std::string_view header_value);

/**
 * @brief Parse Basic Authorization header (throws on error)
 *
 * @param header_value Authorization header value
 * @return Parsed credentials
 * @throws std::runtime_error if parsing fails
 */
[[nodiscard]] basic_credentials parse_basic_auth_throw(std::string_view header_value);

/**
 * @brief Try to parse Basic Authorization header
 *
 * @param header_value Authorization header value
 * @return Parsed credentials, or nullopt if invalid
 */
[[nodiscard]] std::optional<basic_credentials> try_parse_basic_auth(std::string_view header_value) noexcept;

/**
 * @brief Generate Basic Authorization header value
 *
 * Creates: "Basic <base64(username:password)>"
 *
 * @param username Username
 * @param password Password
 * @return Authorization header value
 */
[[nodiscard]] std::string make_basic_auth(std::string_view username, std::string_view password);

/**
 * @brief Generate Basic Authorization header value from credentials
 *
 * @param creds Credentials
 * @return Authorization header value
 */
[[nodiscard]] std::string make_basic_auth(const basic_credentials& creds);

// ============================================================================
// WWW-Authenticate Header Generation
// ============================================================================

/**
 * @brief WWW-Authenticate challenge
 */
struct auth_challenge {
    auth_scheme scheme = auth_scheme::basic;
    std::string realm;
    std::string charset = "UTF-8";
    bool stale = false;  // For Digest, indicates nonce is stale

    /**
     * @brief Create a Basic authentication challenge
     */
    static auth_challenge basic(std::string realm_name) {
        auth_challenge c;
        c.scheme = auth_scheme::basic;
        c.realm = std::move(realm_name);
        return c;
    }
};

/**
 * @brief Generate WWW-Authenticate header value
 *
 * Creates: "Basic realm=\"<realm>\", charset=\"UTF-8\""
 *
 * @param challenge Authentication challenge
 * @return WWW-Authenticate header value
 */
[[nodiscard]] std::string make_www_authenticate(const auth_challenge& challenge);

/**
 * @brief Generate WWW-Authenticate header for Basic auth
 *
 * @param realm Realm name
 * @return WWW-Authenticate header value
 */
[[nodiscard]] std::string make_www_authenticate_basic(std::string_view realm);

// ============================================================================
// Utility Functions
// ============================================================================

/**
 * @brief Check if a request needs authentication
 *
 * Checks if the response status is 401 Unauthorized.
 *
 * @param status_code HTTP status code
 * @return true if authentication is required
 */
[[nodiscard]] bool needs_authentication(int status_code) noexcept;

/**
 * @brief Extract Bearer token from Authorization header
 *
 * @param header_value Authorization header value
 * @return Bearer token, or nullopt if not a Bearer token
 */
[[nodiscard]] std::optional<std::string> extract_bearer_token(std::string_view header_value) noexcept;

/**
 * @brief Quote a string for use in authentication headers
 *
 * @param str String to quote
 * @return Quoted string
 */
[[nodiscard]] std::string quote_auth_value(std::string_view str);

/**
 * @brief Unquote a string from authentication headers
 *
 * @param str Quoted string
 * @return Unquoted string
 */
[[nodiscard]] std::string unquote_auth_value(std::string_view str);

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_AUTH_HPP

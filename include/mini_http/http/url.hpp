/**
 * @file url.hpp
 * @brief URL parsing and manipulation
 *
 * This file provides URL parsing, encoding/decoding, and query string handling
 * according to RFC 3986.
 */

#ifndef MINI_HTTP_HTTP_URL_HPP
#define MINI_HTTP_HTTP_URL_HPP

#include "../core/result.hpp"

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mini_http {
namespace http {

// ============================================================================
// URL Encoding/Decoding
// ============================================================================

/**
 * @brief URL-encode a string (percent-encoding)
 *
 * Encodes characters that are not allowed in URL components.
 *
 * @param input String to encode
 * @param encode_slash If false, '/' is not encoded (useful for path encoding)
 * @return URL-encoded string
 */
[[nodiscard]] std::string url_encode(std::string_view input, bool encode_slash = true);

/**
 * @brief URL-decode a string (percent-decoding)
 *
 * Decodes %XX sequences to their character equivalents.
 *
 * @param input String to decode
 * @return Decoded string, or error if invalid encoding
 */
[[nodiscard]] Result<std::string> url_decode(std::string_view input);

/**
 * @brief URL-decode a string (throws on error)
 *
 * @param input String to decode
 * @return Decoded string
 * @throws std::runtime_error if decoding fails
 */
[[nodiscard]] std::string url_decode_throw(std::string_view input);

// ============================================================================
// Query String
// ============================================================================

/**
 * @brief Query string parameter container
 *
 * Stores key-value pairs from a query string.
 * Preserves order of parameters and supports multiple values for the same key.
 */
class query_params {
public:
    /// Parameter entry (key-value pair)
    struct param {
        std::string key;
        std::string value;
    };

    using iterator = std::vector<param>::iterator;
    using const_iterator = std::vector<param>::const_iterator;
    using size_type = std::size_t;

    /// Default constructor
    query_params() = default;

    /// Parse from query string
    explicit query_params(std::string_view query_string);

    // =========================================================================
    // Element access
    // =========================================================================

    /**
     * @brief Get the first value for a key
     *
     * @param key Parameter name (case-sensitive)
     * @return First value, or nullopt if not found
     */
    [[nodiscard]] std::optional<std::string> get(std::string_view key) const noexcept;

    /**
     * @brief Get all values for a key
     *
     * @param key Parameter name
     * @return Vector of values
     */
    [[nodiscard]] std::vector<std::string> get_all(std::string_view key) const;

    /**
     * @brief Check if a key exists
     */
    [[nodiscard]] bool contains(std::string_view key) const noexcept;

    /**
     * @brief Count parameters with a given key
     */
    [[nodiscard]] size_type count(std::string_view key) const noexcept;

    // =========================================================================
    // Modifiers
    // =========================================================================

    /**
     * @brief Add a parameter
     */
    void add(std::string key, std::string value);

    /**
     * @brief Set a parameter (removes existing values)
     */
    void set(std::string key, std::string value);

    /**
     * @brief Remove all parameters with a given key
     * @return Number of parameters removed
     */
    size_type erase(std::string_view key);

    /**
     * @brief Clear all parameters
     */
    void clear() noexcept;

    // =========================================================================
    // Capacity
    // =========================================================================

    /// Check if empty
    [[nodiscard]] bool empty() const noexcept { return params_.empty(); }

    /// Get number of parameters
    [[nodiscard]] size_type size() const noexcept { return params_.size(); }

    // =========================================================================
    // Iteration
    // =========================================================================

    [[nodiscard]] iterator begin() noexcept { return params_.begin(); }
    [[nodiscard]] iterator end() noexcept { return params_.end(); }
    [[nodiscard]] const_iterator begin() const noexcept { return params_.begin(); }
    [[nodiscard]] const_iterator end() const noexcept { return params_.end(); }
    [[nodiscard]] const_iterator cbegin() const noexcept { return params_.cbegin(); }
    [[nodiscard]] const_iterator cend() const noexcept { return params_.cend(); }

    // =========================================================================
    // Conversion
    // =========================================================================

    /**
     * @brief Convert to query string format
     *
     * @return Query string without leading '?'
     */
    [[nodiscard]] std::string to_string() const;

    /**
     * @brief Parse a query string
     *
     * @param query_string Query string (with or without leading '?')
     */
    void parse(std::string_view query_string);

private:
    std::vector<param> params_;
};

// ============================================================================
// URL Class
// ============================================================================

/**
 * @brief Parsed URL components
 *
 * Represents a parsed URL with all its components according to RFC 3986:
 *
 *     scheme://[userinfo@]host[:port][/path][?query][#fragment]
 *
 * Examples:
 *     http://example.com:8080/path?query=1#frag
 *     https://user:pass@host.com/path
 *     /relative/path?query=1
 *     ?query_only=1
 */
class url {
public:
    /// Default constructor (empty URL)
    url() = default;

    /// Parse from string
    explicit url(std::string_view url_string);

    // =========================================================================
    // Factory functions
    // =========================================================================

    /**
     * @brief Parse a URL string
     * @return Parsed URL or error
     */
    [[nodiscard]] static Result<url> parse(std::string_view url_string);

    /**
     * @brief Create a URL from components
     */
    [[nodiscard]] static url make(
        std::string scheme,
        std::string host,
        std::string path = "/",
        std::uint16_t port = 0,
        std::string userinfo = {}
    );

    // =========================================================================
    // Component access
    // =========================================================================

    /// Get the scheme (e.g., "http", "https")
    [[nodiscard]] const std::string& scheme() const noexcept { return scheme_; }

    /// Get the userinfo (e.g., "user:pass")
    [[nodiscard]] const std::string& userinfo() const noexcept { return userinfo_; }

    /// Get the host
    [[nodiscard]] const std::string& host() const noexcept { return host_; }

    /// Get the port (0 if not specified)
    [[nodiscard]] std::uint16_t port() const noexcept { return port_; }

    /// Get the effective port (default port if not specified)
    [[nodiscard]] std::uint16_t effective_port() const noexcept;

    /// Get the path
    [[nodiscard]] const std::string& path() const noexcept { return path_; }

    /// Get the query string (without '?')
    [[nodiscard]] const std::string& query() const noexcept { return query_; }

    /// Get the fragment (without '#')
    [[nodiscard]] const std::string& fragment() const noexcept { return fragment_; }

    /// Get parsed query parameters
    [[nodiscard]] const query_params& query_params() const noexcept { return query_params_; }

    /// Check if URL is absolute (has scheme)
    [[nodiscard]] bool is_absolute() const noexcept { return !scheme_.empty(); }

    /// Check if URL is relative
    [[nodiscard]] bool is_relative() const noexcept { return scheme_.empty(); }

    /// Check if URL is empty
    [[nodiscard]] bool empty() const noexcept;

    // =========================================================================
    // Modifiers
    // =========================================================================

    /// Set the scheme
    void scheme(std::string s) { scheme_ = std::move(s); }

    /// Set the userinfo
    void userinfo(std::string u) { userinfo_ = std::move(u); }

    /// Set the host
    void host(std::string h) { host_ = std::move(h); }

    /// Set the port
    void port(std::uint16_t p) { port_ = p; }

    /// Set the path
    void path(std::string p);

    /// Set the query string
    void query(std::string q);

    /// Set the fragment
    void fragment(std::string f) { fragment_ = std::move(f); }

    /// Set query parameters
    void query_params(class query_params qp);

    // =========================================================================
    // Conversion
    // =========================================================================

    /**
     * @brief Convert to absolute URL string
     *
     * @return Full URL string
     */
    [[nodiscard]] std::string to_string() const;

    /**
     * @brief Get the path with query string (for HTTP requests)
     *
     * @return Path + query (e.g., "/path?query=1")
     */
    [[nodiscard]] std::string request_target() const;

    // =========================================================================
    // Path operations
    // =========================================================================

    /**
     * @brief Normalize the path (resolve . and ..)
     *
     * Examples:
     *   /a/b/../c     -> /a/c
     *   /a/./b/./c    -> /a/b/c
     *   /a/b/../../c  -> /c
     */
    void normalize_path();

    /**
     * @brief Append to the path
     */
    void append_path(std::string_view component);

    /**
     * @brief Join with a relative path
     */
    [[nodiscard]] url join(std::string_view relative) const;

    // =========================================================================
    // Comparison
    // =========================================================================

    bool operator==(const url& other) const;
    bool operator!=(const url& other) const { return !(*this == other); }

private:
    std::string scheme_;
    std::string userinfo_;
    std::string host_;
    std::uint16_t port_ = 0;
    std::string path_;
    std::string query_;
    std::string fragment_;
    class query_params query_params_;

    void parse_query_params();
};

// ============================================================================
// Utility functions
// ============================================================================

/**
 * @brief Parse a URL path into segments
 *
 * @param path URL path
 * @return Vector of path segments (decoded)
 */
[[nodiscard]] std::vector<std::string> split_path(std::string_view path);

/**
 * @brief Join path segments into a path string
 *
 * @param segments Path segments
 * @return Encoded path string
 */
[[nodiscard]] std::string join_path(const std::vector<std::string>& segments);

/**
 * @brief Get file extension from path
 *
 * @param path URL path
 * @return Extension including dot (e.g., ".html"), or empty string
 */
[[nodiscard]] std::string get_extension(std::string_view path);

/**
 * @brief Get filename from path
 *
 * @param path URL path
 * @return Filename (last segment), or empty string
 */
[[nodiscard]] std::string get_filename(std::string_view path);

/**
 * @brief Get directory from path
 *
 * @param path URL path
 * @return Directory path (everything before the last '/')
 */
[[nodiscard]] std::string get_directory(std::string_view path);

/**
 * @brief Check if a string is a valid HTTP URL scheme
 */
[[nodiscard]] bool is_valid_scheme(std::string_view scheme);

/**
 * @brief Get default port for a scheme
 *
 * @param scheme URL scheme (e.g., "http", "https")
 * @return Default port number, or 0 if unknown
 */
[[nodiscard]] std::uint16_t default_port_for_scheme(std::string_view scheme);

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_URL_HPP

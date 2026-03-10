/**
 * @file cache.hpp
 * @brief HTTP Caching headers (ETag, Last-Modified, If-Modified-Since, etc.)
 *
 * This file provides HTTP caching header handling as defined in RFC 7232:
 * - ETag (Entity Tag) for cache validation
 * - Last-Modified for timestamp-based validation
 * - Conditional request handling (If-Match, If-None-Match, If-Modified-Since, etc.)
 */

#ifndef MINI_HTTP_HTTP_CACHE_HPP
#define MINI_HTTP_HTTP_CACHE_HPP

#include "../core/result.hpp"

#include <chrono>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mini_http {
namespace http {

// ============================================================================
// ETag (Entity Tag)
// ============================================================================

/**
 * @brief Entity Tag for cache validation
 *
 * ETags are opaque identifiers for a specific version of a resource.
 * They can be either strong (exact match) or weak (semantic equivalence).
 *
 * Format:
 *   - Strong: "etag-value"
 *   - Weak: W/"etag-value"
 *
 * Example:
 *   @code
 *   etag strong_tag("abc123");
 *   etag weak_tag("xyz789", etag::weakness::weak);
 *
 *   // From header
 *   auto et = etag::parse("\"abc123\"");
 *   auto wet = etag::parse("W/\"xyz789\"");
 *   @endcode
 */
class etag {
public:
    /**
     * @brief ETag weakness indicator
     */
    enum class weakness {
        strong,  ///< Strong ETag (exact match required)
        weak     ///< Weak ETag (semantic equivalence)
    };

    /// Default constructor (empty etag)
    etag() = default;

    /**
     * @brief Construct a strong ETag
     *
     * @param value ETag value (without quotes)
     */
    explicit etag(std::string value);

    /**
     * @brief Construct an ETag with specified weakness
     *
     * @param value ETag value (without quotes)
     * @param w Weakness indicator
     */
    etag(std::string value, weakness w);

    // =========================================================================
    // Parsing
    // =========================================================================

    /**
     * @brief Parse ETag from header value
     *
     * @param value ETag header value (e.g., "\"abc123\"" or "W/\"xyz789\"")
     * @return Parsed ETag or error
     */
    [[nodiscard]] static Result<etag> parse(std::string_view value);

    /**
     * @brief Parse ETag (throws on error)
     */
    [[nodiscard]] static etag parse_throw(std::string_view value);

    /**
     * @brief Try to parse ETag, returns nullopt on failure
     */
    [[nodiscard]] static std::optional<etag> try_parse(std::string_view value) noexcept;

    // =========================================================================
    // Factory functions
    // =========================================================================

    /**
     * @brief Create a strong ETag
     */
    [[nodiscard]] static etag strong(std::string value);

    /**
     * @brief Create a weak ETag
     */
    [[nodiscard]] static etag weak(std::string value);

    /**
     * @brief Generate ETag from content (hash-based)
     *
     * Creates a strong ETag by hashing the content.
     *
     * @param content Content to hash
     * @return Strong ETag based on content hash
     */
    [[nodiscard]] static etag from_content(std::string_view content);

    /**
     * @brief Generate ETag from file info
     *
     * Creates a weak ETag from file size and modification time.
     *
     * @param size File size in bytes
     * @param mtime Modification time (Unix timestamp)
     * @return Weak ETag
     */
    [[nodiscard]] static etag from_file_info(
        std::uint64_t size,
        std::int64_t mtime
    );

    // =========================================================================
    // Accessors
    // =========================================================================

    /// Get the ETag value (without quotes)
    [[nodiscard]] const std::string& value() const noexcept { return value_; }

    /// Check if this is a weak ETag
    [[nodiscard]] bool is_weak() const noexcept { return weakness_ == weakness::weak; }

    /// Check if this is a strong ETag
    [[nodiscard]] bool is_strong() const noexcept { return weakness_ == weakness::strong; }

    /// Check if empty
    [[nodiscard]] bool empty() const noexcept { return value_.empty(); }

    // =========================================================================
    // Comparison
    // =========================================================================

    /**
     * @brief Compare two ETags for strong equality
     *
     * Two ETags are strongly equal if:
     * - Both are strong
     * - Their values are identical
     *
     * @param other ETag to compare
     * @return true if strongly equal
     */
    [[nodiscard]] bool strong_equals(const etag& other) const noexcept;

    /**
     * @brief Compare two ETags for weak equality
     *
     * Two ETags are weakly equal if their values are identical,
     * regardless of weakness.
     *
     * @param other ETag to compare
     * @return true if weakly equal
     */
    [[nodiscard]] bool weak_equals(const etag& other) const noexcept;

    // =========================================================================
    // Conversion
    // =========================================================================

    /**
     * @brief Convert to header value format
     *
     * @return ETag in header format (e.g., "\"abc123\"" or "W/\"xyz789\"")
     */
    [[nodiscard]] std::string to_string() const;

    // =========================================================================
    // Comparison operators
    // =========================================================================

    bool operator==(const etag& other) const noexcept;
    bool operator!=(const etag& other) const noexcept { return !(*this == other); }

private:
    std::string value_;
    weakness weakness_ = weakness::strong;
};

// ============================================================================
// ETag List (for If-Match, If-None-Match)
// ============================================================================

/**
 * @brief List of ETags for conditional requests
 *
 * Used for If-Match and If-None-Match headers.
 * Supports the special "*" value which matches any ETag.
 *
 * Example:
 *   @code
 *   auto list = etag_list::parse("\"a\", \"b\", W/\"c\"");
 *   list.matches(etag("a"));  // true
 *   list.matches(etag("x"));  // false
 *
 *   auto wildcard = etag_list::parse("*");
 *   wildcard.matches(any_etag);  // always true
 *   @endcode
 */
class etag_list {
public:
    /// Default constructor (empty list)
    etag_list() = default;

    /**
     * @brief Parse ETag list from header value
     *
     * @param value Header value (e.g., "\"a\", \"b\"" or "*")
     * @return Parsed ETag list or error
     */
    [[nodiscard]] static Result<etag_list> parse(std::string_view value);

    /**
     * @brief Parse ETag list (throws on error)
     */
    [[nodiscard]] static etag_list parse_throw(std::string_view value);

    /**
     * @brief Try to parse ETag list
     */
    [[nodiscard]] static std::optional<etag_list> try_parse(std::string_view value) noexcept;

    // =========================================================================
    // Wildcard handling
    // =========================================================================

    /**
     * @brief Create a wildcard ETag list (matches anything)
     */
    [[nodiscard]] static etag_list wildcard();

    /// Check if this is a wildcard list
    [[nodiscard]] bool is_wildcard() const noexcept { return wildcard_; }

    // =========================================================================
    // ETag operations
    // =========================================================================

    /**
     * @brief Add an ETag to the list
     */
    void add(etag e);

    /**
     * @brief Remove an ETag from the list
     */
    bool remove(const etag& e);

    /**
     * @brief Check if the list is empty
     */
    [[nodiscard]] bool empty() const noexcept;

    /**
     * @brief Get number of ETags in the list
     */
    [[nodiscard]] std::size_t size() const noexcept;

    /**
     * @brief Get all ETags
     */
    [[nodiscard]] const std::vector<etag>& etags() const noexcept { return etags_; }

    // =========================================================================
    // Matching
    // =========================================================================

    /**
     * @brief Check if an ETag matches any in this list (weak comparison)
     *
     * @param e ETag to check
     * @return true if e matches any ETag in the list (or wildcard)
     */
    [[nodiscard]] bool matches_weak(const etag& e) const noexcept;

    /**
     * @brief Check if an ETag matches any in this list (strong comparison)
     *
     * @param e ETag to check (must be strong)
     * @return true if e strongly matches any strong ETag in the list
     */
    [[nodiscard]] bool matches_strong(const etag& e) const noexcept;

    // =========================================================================
    // Conversion
    // =========================================================================

    /**
     * @brief Convert to header value format
     */
    [[nodiscard]] std::string to_string() const;

private:
    std::vector<etag> etags_;
    bool wildcard_ = false;
};

// ============================================================================
// Last-Modified Header
// ============================================================================

/**
 * @brief Last-Modified header handling
 *
 * Represents the last modification timestamp of a resource.
 * Used for conditional requests with If-Modified-Since.
 *
 * Example:
 *   @code
 *   // Generate from file
 *   auto lm = last_modified::from_file_info(mtime);
 *
 *   // Parse from header
 *   auto parsed = last_modified::parse("Wed, 21 Oct 2015 07:28:00 GMT");
 *
 *   // Convert to string
 *   std::string header = lm.to_string();
 *   @endcode
 */
class last_modified {
public:
    using time_point = std::chrono::system_clock::time_point;

    /// Default constructor (epoch)
    last_modified() = default;

    /**
     * @brief Construct from time point
     */
    explicit last_modified(time_point time);

    /**
     * @brief Construct from time_t
     */
    explicit last_modified(std::time_t time);

    // =========================================================================
    // Parsing
    // =========================================================================

    /**
     * @brief Parse Last-Modified header value
     *
     * Accepts RFC 1123 format: "Wed, 21 Oct 2015 07:28:00 GMT"
     */
    [[nodiscard]] static Result<last_modified> parse(std::string_view value);

    /**
     * @brief Parse Last-Modified (throws on error)
     */
    [[nodiscard]] static last_modified parse_throw(std::string_view value);

    /**
     * @brief Try to parse Last-Modified
     */
    [[nodiscard]] static std::optional<last_modified> try_parse(std::string_view value) noexcept;

    // =========================================================================
    // Factory functions
    // =========================================================================

    /**
     * @brief Create from current time
     */
    [[nodiscard]] static last_modified now();

    /**
     * @brief Create from file modification time
     */
    [[nodiscard]] static std::optional<last_modified> from_file(std::string_view path) noexcept;

    // =========================================================================
    // Accessors
    // =========================================================================

    /// Get the time point
    [[nodiscard]] time_point time() const noexcept { return time_; }

    /// Get as time_t
    [[nodiscard]] std::time_t time_t() const noexcept;

    // =========================================================================
    // Conversion
    // =========================================================================

    /// Convert to RFC 1123 string
    [[nodiscard]] std::string to_string() const;

    // =========================================================================
    // Comparison
    // =========================================================================

    bool operator==(const last_modified& other) const noexcept;
    bool operator!=(const last_modified& other) const noexcept { return !(*this == other); }
    bool operator<(const last_modified& other) const noexcept;
    bool operator<=(const last_modified& other) const noexcept;
    bool operator>(const last_modified& other) const noexcept;
    bool operator>=(const last_modified& other) const noexcept;

private:
    time_point time_ = {};
};

// ============================================================================
// If-Modified-Since Header
// ============================================================================

/**
 * @brief If-Modified-Since conditional request handling
 *
 * Used to make a request conditional on the resource being modified.
 *
 * Example:
 *   @code
 *   if_modified_since ims;
 *   ims.set_time(last_modified_time);
 *
 *   // Check if resource was modified
 *   if (ims.is_modified(resource_last_modified)) {
 *       // Send full response
 *   } else {
 *       // Send 304 Not Modified
 *   }
 *   @endcode
 */
class if_modified_since {
public:
    using time_point = std::chrono::system_clock::time_point;

    /// Default constructor (no condition)
    if_modified_since() = default;

    /**
     * @brief Construct from time point
     */
    explicit if_modified_since(time_point time);

    /**
     * @brief Construct from last_modified
     */
    explicit if_modified_since(const last_modified& lm);

    // =========================================================================
    // Parsing
    // =========================================================================

    /**
     * @brief Parse If-Modified-Since header value
     */
    [[nodiscard]] static Result<if_modified_since> parse(std::string_view value);

    /**
     * @brief Parse If-Modified-Since (throws on error)
     */
    [[nodiscard]] static if_modified_since parse_throw(std::string_view value);

    /**
     * @brief Try to parse If-Modified-Since
     */
    [[nodiscard]] static std::optional<if_modified_since> try_parse(std::string_view value) noexcept;

    // =========================================================================
    // Accessors
    // =========================================================================

    /// Get the time point
    [[nodiscard]] time_point time() const noexcept { return time_; }

    /// Check if condition is set
    [[nodiscard]] bool has_value() const noexcept { return has_value_; }

    /// Set the time
    void set_time(time_point time);

    /// Set from last_modified
    void set(const last_modified& lm);

    /// Clear the condition
    void clear() noexcept;

    // =========================================================================
    // Conditional checking
    // =========================================================================

    /**
     * @brief Check if resource was modified since this time
     *
     * @param resource_time Resource's last modification time
     * @return true if resource was modified (should send content)
     *         false if not modified (should send 304)
     */
    [[nodiscard]] bool is_modified(time_point resource_time) const noexcept;

    /**
     * @brief Check if resource was modified (using last_modified)
     */
    [[nodiscard]] bool is_modified(const last_modified& lm) const noexcept;

    // =========================================================================
    // Conversion
    // =========================================================================

    /// Convert to RFC 1123 string
    [[nodiscard]] std::string to_string() const;

private:
    time_point time_ = {};
    bool has_value_ = false;
};

// ============================================================================
// Cache-Control Header
// ============================================================================

/**
 * @brief Cache-Control directive
 */
enum class cache_directive {
    no_cache,           ///< Must validate with origin server
    no_store,           ///< Do not store any part of request/response
    no_transform,       ///< Do not transform the response
    only_if_cached,     ///< Only return cached response
    must_revalidate,    ///< Must revalidate stale responses
    public_,            ///< Response may be cached by any cache
    private_,           ///< Response is intended for single user
    max_age,            ///< Maximum age in seconds
    max_stale,          ///< Accept stale responses
    min_fresh,          ///< Require fresh responses
    stale_while_revalidate,  ///< Allow stale while revalidating
    stale_if_error,     ///< Allow stale if error
    immutable           ///< Resource will not change
};

/**
 * @brief Cache-Control header representation
 *
 * Example:
 *   @code
 *   auto cc = cache_control::parse("max-age=3600, public");
 *   auto max_age = cc.max_age();  // 3600
 *   cc.is_public();  // true
 *   cc.is_no_cache();  // false
 *   @endcode
 */
class cache_control {
public:
    /// Default constructor
    cache_control() = default;

    /**
     * @brief Parse Cache-Control header value
     */
    [[nodiscard]] static Result<cache_control> parse(std::string_view value);

    /**
     * @brief Parse Cache-Control (throws on error)
     */
    [[nodiscard]] static cache_control parse_throw(std::string_view value);

    /**
     * @brief Try to parse Cache-Control
     */
    [[nodiscard]] static std::optional<cache_control> try_parse(std::string_view value) noexcept;

    // =========================================================================
    // Factory functions
    // =========================================================================

    /// Create no-cache directive
    [[nodiscard]] static cache_control no_cache();

    /// Create no-store directive
    [[nodiscard]] static cache_control no_store();

    /// Create max-age directive
    [[nodiscard]] static cache_control max_age(std::uint64_t seconds);

    /// Create private directive
    [[nodiscard]] static cache_control private_();

    /// Create public directive
    [[nodiscard]] static cache_control public_();

    // =========================================================================
    // Directive access
    // =========================================================================

    /// Check if no-cache is set
    [[nodiscard]] bool is_no_cache() const noexcept { return no_cache_; }

    /// Check if no-store is set
    [[nodiscard]] bool is_no_store() const noexcept { return no_store_; }

    /// Check if must-revalidate is set
    [[nodiscard]] bool is_must_revalidate() const noexcept { return must_revalidate_; }

    /// Check if public is set
    [[nodiscard]] bool is_public() const noexcept { return is_public_; }

    /// Check if private is set
    [[nodiscard]] bool is_private() const noexcept { return is_private_; }

    /// Check if immutable is set
    [[nodiscard]] bool is_immutable() const noexcept { return immutable_; }

    /// Check if no-transform is set
    [[nodiscard]] bool is_no_transform() const noexcept { return no_transform_; }

    /// Get max-age (in seconds), or nullopt if not set
    [[nodiscard]] std::optional<std::uint64_t> max_age() const noexcept;

    /// Get stale-while-revalidate (in seconds)
    [[nodiscard]] std::optional<std::uint64_t> stale_while_revalidate() const noexcept;

    /// Get stale-if-error (in seconds)
    [[nodiscard]] std::optional<std::uint64_t> stale_if_error() const noexcept;

    // =========================================================================
    // Directive setters
    // =========================================================================

    void set_no_cache(bool value = true) noexcept { no_cache_ = value; }
    void set_no_store(bool value = true) noexcept { no_store_ = value; }
    void set_must_revalidate(bool value = true) noexcept { must_revalidate_ = value; }
    void set_public(bool value = true) noexcept { is_public_ = value; }
    void set_private(bool value = true) noexcept { is_private_ = value; }
    void set_immutable(bool value = true) noexcept { immutable_ = value; }
    void set_no_transform(bool value = true) noexcept { no_transform_ = value; }
    void set_max_age(std::uint64_t seconds);
    void set_stale_while_revalidate(std::uint64_t seconds);
    void set_stale_if_error(std::uint64_t seconds);

    // =========================================================================
    // Conversion
    // =========================================================================

    /// Convert to header value string
    [[nodiscard]] std::string to_string() const;

    // =========================================================================
    // Comparison
    // =========================================================================

    bool operator==(const cache_control& other) const noexcept;
    bool operator!=(const cache_control& other) const noexcept { return !(*this == other); }

private:
    bool no_cache_ = false;
    bool no_store_ = false;
    bool must_revalidate_ = false;
    bool is_public_ = false;
    bool is_private_ = false;
    bool immutable_ = false;
    bool no_transform_ = false;
    std::optional<std::uint64_t> max_age_;
    std::optional<std::uint64_t> stale_while_revalidate_;
    std::optional<std::uint64_t> stale_if_error_;
};

// ============================================================================
// Conditional Request Utilities
// ============================================================================

/**
 * @brief Result of conditional request evaluation
 */
enum class condition_result {
    match,      ///< Condition matched (proceed with request)
    no_match,   ///< Condition did not match (If-Match/If-None-Match failed)
    not_modified ///< Resource not modified (304 response)
};

/**
 * @brief Evaluate If-Match condition
 *
 * @param if_match If-Match header value (or nullopt if not present)
 * @param resource_etag Resource's current ETag
 * @return condition_result::match if condition passes
 */
[[nodiscard]] condition_result evaluate_if_match(
    const std::optional<etag_list>& if_match,
    const etag& resource_etag
) noexcept;

/**
 * @brief Evaluate If-None-Match condition
 *
 * @param if_none_match If-None-Match header value (or nullopt if not present)
 * @param resource_etag Resource's current ETag
 * @return condition_result::not_modified if ETag matches, match otherwise
 */
[[nodiscard]] condition_result evaluate_if_none_match(
    const std::optional<etag_list>& if_none_match,
    const etag& resource_etag
) noexcept;

/**
 * @brief Evaluate If-Modified-Since condition
 *
 * @param if_modified_since If-Modified-Since header (or nullopt if not present)
 * @param last_modified Resource's last modification time
 * @return condition_result::not_modified if not modified, match otherwise
 */
[[nodiscard]] condition_result evaluate_if_modified_since(
    const std::optional<if_modified_since>& ims,
    const last_modified& resource_lm
) noexcept;

/**
 * @brief Evaluate If-Unmodified-Since condition
 *
 * @param if_unmodified_since If-Unmodified-Since header
 * @param last_modified Resource's last modification time
 * @return condition_result::match if resource hasn't been modified
 */
[[nodiscard]] condition_result evaluate_if_unmodified_since(
    const std::optional<last_modified>& if_unmodified_since,
    const last_modified& resource_lm
) noexcept;

/**
 * @brief Generate ETag from content hash (SHA-256 based)
 *
 * @param content Content to hash
 * @return Strong ETag
 */
[[nodiscard]] etag generate_etag(std::string_view content);

/**
 * @brief Generate weak ETag from file information
 *
 * @param size File size
 * @param mtime Modification time
 * @return Weak ETag
 */
[[nodiscard]] etag generate_weak_etag(std::uint64_t size, std::int64_t mtime);

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_CACHE_HPP

/**
 * @file content_negotiation.hpp
 * @brief HTTP Content Negotiation (RFC 7231 Section 5.3)
 *
 * This file provides parsing and handling for Accept-* headers:
 * - Accept: Content-Types that are acceptable
 * - Accept-Encoding: Acceptable content codings (gzip, deflate, etc.)
 * - Accept-Language: Acceptable natural languages
 * - Accept-Charset: Acceptable character sets
 *
 * All headers support quality values (q) for preference weighting.
 */

#ifndef MINI_HTTP_HTTP_CONTENT_NEGOTIATION_HPP
#define MINI_HTTP_HTTP_CONTENT_NEGOTIATION_HPP

#include "../core/result.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mini_http {
namespace http {

// ============================================================================
// Quality Value (q-value)
// ============================================================================

/**
 * @brief Quality value for content negotiation
 *
 * Quality values range from 0 to 1 with up to 3 decimal places.
 * Default value is 1.0 (highest preference).
 *
 * Example:
 *   @code
 *   qvalue q1;        // 1.0
 *   qvalue q2(0.8);   // 0.8
 *   qvalue q3(0);     // 0.0 (not acceptable)
 *   @endcode
 */
class qvalue {
public:
    /// Default constructor (q=1.0)
    qvalue() = default;

    /// Construct from integer (0-1)
    explicit qvalue(int q);

    /// Construct from float (0.0-1.0)
    explicit qvalue(float q);

    /// Construct from string (e.g., "0.8", "1.000")
    static Result<qvalue> parse(std::string_view str);
    static std::optional<qvalue> try_parse(std::string_view str) noexcept;

    /// Get the quality value (0-1000, where 1000 = 1.0)
    [[nodiscard]] int value() const noexcept { return value_; }

    /// Get as float (0.0-1.0)
    [[nodiscard]] float to_float() const noexcept { return value_ / 1000.0f; }

    /// Check if acceptable (q > 0)
    [[nodiscard]] bool acceptable() const noexcept { return value_ > 0; }

    /// Convert to string
    [[nodiscard]] std::string to_string() const;

    // Comparison
    bool operator==(const qvalue& other) const noexcept { return value_ == other.value_; }
    bool operator!=(const qvalue& other) const noexcept { return value_ != other.value_; }
    bool operator<(const qvalue& other) const noexcept { return value_ < other.value_; }
    bool operator<=(const qvalue& other) const noexcept { return value_ <= other.value_; }
    bool operator>(const qvalue& other) const noexcept { return value_ > other.value_; }
    bool operator>=(const qvalue& other) const noexcept { return value_ >= other.value_; }

    /// Default quality value (1.0)
    static qvalue max() { return qvalue(1000); }

    /// Minimum quality value (0.0)
    static qvalue min() { return qvalue(0); }

private:
    int value_ = 1000;  // Stored as 0-1000 (for 0.000-1.000)
};

// ============================================================================
// Media Range (for Accept header)
// ============================================================================

/**
 * @brief Media range with quality value and parameters
 *
 * Represents a single entry in the Accept header.
 *
 * Example:
 *   @code
 *   // text/html;q=0.8;level=1
 *   auto mr = media_range::parse("text/html;q=0.8;level=1");
 *   mr.type();       // "text"
 *   mr.subtype();    // "html"
 *   mr.q();          // 0.8
 *   mr.param("level"); // "1"
 *   @endcode
 */
class media_range {
public:
    /// Default constructor
    media_range() = default;

    /// Construct from type/subtype
    media_range(std::string type, std::string subtype);

    /// Parse from Accept header value
    static Result<media_range> parse(std::string_view value);
    static std::optional<media_range> try_parse(std::string_view value) noexcept;

    // =========================================================================
    // Accessors
    // =========================================================================

    [[nodiscard]] const std::string& type() const noexcept { return type_; }
    [[nodiscard]] const std::string& subtype() const noexcept { return subtype_; }
    [[nodiscard]] qvalue q() const noexcept { return q_; }
    [[nodiscard]] std::optional<std::string> param(std::string_view name) const noexcept;

    /// Check if this is a wildcard type (*/*)
    [[nodiscard]] bool is_wildcard() const noexcept;

    /// Check if type is wildcard (*/subtype)
    [[nodiscard]] bool is_type_wildcard() const noexcept;

    /// Check if subtype is wildcard (type/*)
    [[nodiscard]] bool is_subtype_wildcard() const noexcept;

    /// Get specificity for sorting (higher = more specific)
    [[nodiscard]] int specificity() const noexcept;

    // =========================================================================
    // Matching
    // =========================================================================

    /// Check if this media range matches a content type
    [[nodiscard]] bool matches(std::string_view type, std::string_view subtype) const noexcept;

    /// Check if this media range matches a media type string
    [[nodiscard]] bool matches(std::string_view content_type) const noexcept;

    // =========================================================================
    // Conversion
    // =========================================================================

    [[nodiscard]] std::string to_string() const;

    // Comparison (for sorting by quality and specificity)
    bool operator==(const media_range& other) const noexcept;
    bool operator<(const media_range& other) const noexcept;

private:
    std::string type_;
    std::string subtype_;
    std::vector<std::pair<std::string, std::string>> params_;
    qvalue q_;
};

// ============================================================================
// Accept Header
// ============================================================================

/**
 * @brief Parsed Accept header
 *
 * Contains a list of media ranges sorted by quality and specificity.
 *
 * Example:
 *   @code
 *   auto accept = accept_header::parse("text/html, application/json;q=0.9");
 *
 *   // Find best match
 *   auto best = accept.best_match({"text/html", "application/json", "text/plain"});
 *   // Returns "text/html" (q=1.0)
 *   @endcode
 */
class accept_header {
public:
    /// Default constructor (accepts anything)
    accept_header() = default;

    /// Parse from Accept header value
    static Result<accept_header> parse(std::string_view value);
    static accept_header parse_throw(std::string_view value);
    static std::optional<accept_header> try_parse(std::string_view value) noexcept;

    /// Create Accept header that accepts anything (*/*)
    static accept_header any();

    // =========================================================================
    // Accessors
    // =========================================================================

    [[nodiscard]] const std::vector<media_range>& ranges() const noexcept { return ranges_; }
    [[nodiscard]] bool empty() const noexcept { return ranges_.empty(); }
    [[nodiscard]] std::size_t size() const noexcept { return ranges_.size(); }

    // =========================================================================
    // Negotiation
    // =========================================================================

    /**
     * @brief Find the best matching content type
     *
     * @param available List of available content types
     * @return Best match or empty string if none
     */
    [[nodiscard]] std::string best_match(const std::vector<std::string>& available) const;

    /**
     * @brief Check if a content type is acceptable
     */
    [[nodiscard]] bool accepts(std::string_view content_type) const noexcept;

    /**
     * @brief Get the quality value for a content type
     */
    [[nodiscard]] qvalue quality(std::string_view content_type) const noexcept;

    // =========================================================================
    // Conversion
    // =========================================================================

    [[nodiscard]] std::string to_string() const;

private:
    std::vector<media_range> ranges_;
};

// ============================================================================
// Accept-Encoding Header
// ============================================================================

/**
 * @brief Single encoding with quality value
 *
 * Example: "gzip;q=0.8"
 */
class encoding_range {
public:
    /// Default constructor
    encoding_range() = default;

    /// Construct from encoding name
    explicit encoding_range(std::string encoding);

    /// Parse from Accept-Encoding value
    static Result<encoding_range> parse(std::string_view value);
    static std::optional<encoding_range> try_parse(std::string_view value) noexcept;

    [[nodiscard]] const std::string& encoding() const noexcept { return encoding_; }
    [[nodiscard]] qvalue q() const noexcept { return q_; }
    [[nodiscard]] bool is_identity() const noexcept;
    [[nodiscard]] bool is_wildcard() const noexcept;

    [[nodiscard]] std::string to_string() const;

    bool operator==(const encoding_range& other) const noexcept;
    bool operator<(const encoding_range& other) const noexcept;

private:
    std::string encoding_;
    qvalue q_;
};

/**
 * @brief Parsed Accept-Encoding header
 *
 * Example:
 *   @code
 *   auto ae = accept_encoding::parse("gzip, deflate, br;q=0.8, *;q=0.1");
 *   ae.accepts("gzip");    // true
 *   ae.accepts("br");      // true (q=0.8)
 *   ae.accepts("bzip2");   // true (q=0.1 via wildcard)
 *   @endcode
 */
class accept_encoding {
public:
    /// Default constructor (accepts identity only)
    accept_encoding();

    /// Parse from Accept-Encoding header value
    static Result<accept_encoding> parse(std::string_view value);
    static accept_encoding parse_throw(std::string_view value);
    static std::optional<accept_encoding> try_parse(std::string_view value) noexcept;

    // =========================================================================
    // Accessors
    // =========================================================================

    [[nodiscard]] const std::vector<encoding_range>& encodings() const noexcept { return encodings_; }
    [[nodiscard]] bool empty() const noexcept { return encodings_.empty(); }

    // =========================================================================
    // Negotiation
    // =========================================================================

    /**
     * @brief Check if an encoding is acceptable
     */
    [[nodiscard]] bool accepts(std::string_view encoding) const noexcept;

    /**
     * @brief Get quality value for an encoding
     */
    [[nodiscard]] qvalue quality(std::string_view encoding) const noexcept;

    /**
     * @brief Find best encoding from available options
     *
     * @param available List of available encodings
     * @return Best encoding or empty string if none acceptable
     */
    [[nodiscard]] std::string best_encoding(const std::vector<std::string>& available) const;

    // =========================================================================
    // Conversion
    // =========================================================================

    [[nodiscard]] std::string to_string() const;

private:
    std::vector<encoding_range> encodings_;
    bool has_wildcard_ = false;
    qvalue wildcard_q_;
};

// ============================================================================
// Accept-Language Header
// ============================================================================

/**
 * @brief Language range with quality value
 *
 * Example: "en-US;q=0.8"
 */
class language_range {
public:
    /// Default constructor
    language_range() = default;

    /// Construct from language tag
    explicit language_range(std::string language);

    /// Parse from Accept-Language value
    static Result<language_range> parse(std::string_view value);
    static std::optional<language_range> try_parse(std::string_view value) noexcept;

    [[nodiscard]] const std::string& language() const noexcept { return language_; }
    [[nodiscard]] qvalue q() const noexcept { return q_; }
    [[nodiscard]] bool is_wildcard() const noexcept;

    /// Check if this range matches a language tag
    [[nodiscard]] bool matches(std::string_view language) const noexcept;

    /// Get specificity (1 for exact, 0 for wildcard)
    [[nodiscard]] int specificity() const noexcept;

    [[nodiscard]] std::string to_string() const;

    bool operator==(const language_range& other) const noexcept;
    bool operator<(const language_range& other) const noexcept;

private:
    std::string language_;
    qvalue q_;
};

/**
 * @brief Parsed Accept-Language header
 *
 * Example:
 *   @code
 *   auto al = accept_language::parse("en-US, en;q=0.8, zh-CN;q=0.6");
 *   al.accepts("en-US");  // true (q=1.0)
 *   al.accepts("en-GB");  // true (q=0.8 via "en" prefix)
 *   al.accepts("zh-TW");  // false (no match)
 *   @endcode
 */
class accept_language {
public:
    /// Default constructor
    accept_language() = default;

    /// Parse from Accept-Language header value
    static Result<accept_language> parse(std::string_view value);
    static accept_language parse_throw(std::string_view value);
    static std::optional<accept_language> try_parse(std::string_view value) noexcept;

    // =========================================================================
    // Accessors
    // =========================================================================

    [[nodiscard]] const std::vector<language_range>& languages() const noexcept { return languages_; }
    [[nodiscard]] bool empty() const noexcept { return languages_.empty(); }

    // =========================================================================
    // Negotiation
    // =========================================================================

    /**
     * @brief Check if a language is acceptable
     */
    [[nodiscard]] bool accepts(std::string_view language) const noexcept;

    /**
     * @brief Get quality value for a language
     */
    [[nodiscard]] qvalue quality(std::string_view language) const noexcept;

    /**
     * @brief Find best language from available options
     */
    [[nodiscard]] std::string best_language(const std::vector<std::string>& available) const;

    // =========================================================================
    // Conversion
    // =========================================================================

    [[nodiscard]] std::string to_string() const;

private:
    std::vector<language_range> languages_;
};

// ============================================================================
// Accept-Charset Header
// ============================================================================

/**
 * @brief Charset range with quality value
 *
 * Example: "utf-8;q=0.8"
 */
class charset_range {
public:
    /// Default constructor
    charset_range() = default;

    /// Construct from charset name
    explicit charset_range(std::string charset);

    /// Parse from Accept-Charset value
    static Result<charset_range> parse(std::string_view value);
    static std::optional<charset_range> try_parse(std::string_view value) noexcept;

    [[nodiscard]] const std::string& charset() const noexcept { return charset_; }
    [[nodiscard]] qvalue q() const noexcept { return q_; }
    [[nodiscard]] bool is_wildcard() const noexcept;

    [[nodiscard]] std::string to_string() const;

    bool operator==(const charset_range& other) const noexcept;
    bool operator<(const charset_range& other) const noexcept;

private:
    std::string charset_;
    qvalue q_;
};

/**
 * @brief Parsed Accept-Charset header
 *
 * Example:
 *   @code
 *   auto ac = accept_charset::parse("utf-8, iso-8859-1;q=0.5");
 *   ac.accepts("utf-8");       // true (q=1.0)
 *   ac.accepts("iso-8859-1");  // true (q=0.5)
 *   ac.accepts("shift-jis");   // false
 *   @endcode
 */
class accept_charset {
public:
    /// Default constructor (UTF-8 only)
    accept_charset();

    /// Parse from Accept-Charset header value
    static Result<accept_charset> parse(std::string_view value);
    static accept_charset parse_throw(std::string_view value);
    static std::optional<accept_charset> try_parse(std::string_view value) noexcept;

    // =========================================================================
    // Accessors
    // =========================================================================

    [[nodiscard]] const std::vector<charset_range>& charsets() const noexcept { return charsets_; }
    [[nodiscard]] bool empty() const noexcept { return charsets_.empty(); }

    // =========================================================================
    // Negotiation
    // =========================================================================

    /**
     * @brief Check if a charset is acceptable
     */
    [[nodiscard]] bool accepts(std::string_view charset) const noexcept;

    /**
     * @brief Get quality value for a charset
     */
    [[nodiscard]] qvalue quality(std::string_view charset) const noexcept;

    /**
     * @brief Find best charset from available options
     */
    [[nodiscard]] std::string best_charset(const std::vector<std::string>& available) const;

    // =========================================================================
    // Conversion
    // =========================================================================

    [[nodiscard]] std::string to_string() const;

private:
    std::vector<charset_range> charsets_;
    bool has_wildcard_ = false;
    qvalue wildcard_q_;
};

// ============================================================================
// Content Negotiation Utilities
// ============================================================================

/**
 * @brief Parse Accept header and find best match
 *
 * Convenience function for common use case.
 *
 * @param accept_header Accept header value
 * @param available List of available content types
 * @return Best match or empty string
 */
[[nodiscard]] std::string negotiate_content_type(
    std::string_view accept_header,
    const std::vector<std::string>& available
);

/**
 * @brief Parse Accept-Encoding and find best encoding
 *
 * @param accept_encoding_header Accept-Encoding header value
 * @param available List of available encodings
 * @return Best encoding or empty string
 */
[[nodiscard]] std::string negotiate_encoding(
    std::string_view accept_encoding_header,
    const std::vector<std::string>& available
);

/**
 * @brief Parse Accept-Language and find best language
 *
 * @param accept_language_header Accept-Language header value
 * @param available List of available languages
 * @return Best language or empty string
 */
[[nodiscard]] std::string negotiate_language(
    std::string_view accept_language_header,
    const std::vector<std::string>& available
);

/**
 * @brief Parse Accept-Charset and find best charset
 *
 * @param accept_charset_header Accept-Charset header value
 * @param available List of available charsets
 * @return Best charset or empty string
 */
[[nodiscard]] std::string negotiate_charset(
    std::string_view accept_charset_header,
    const std::vector<std::string>& available
);

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_CONTENT_NEGOTIATION_HPP

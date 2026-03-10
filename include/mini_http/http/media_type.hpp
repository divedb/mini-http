/**
 * @file media_type.hpp
 * @brief MIME Media Type parsing and handling (RFC 2045, RFC 2616 Section 14.17)
 *
 * This file provides MIME type parsing and Content-Type header handling.
 */

#ifndef MINI_HTTP_HTTP_MEDIA_TYPE_HPP
#define MINI_HTTP_HTTP_MEDIA_TYPE_HPP

#include "../core/result.hpp"
#include "../core/string.hpp"

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace mini_http {
namespace http {

// ============================================================================
// Case-Insensitive Comparator for Parameter Names
// ============================================================================

/**
 * @brief Case-insensitive less comparator for strings
 */
struct case_insensitive_less {
    bool operator()(std::string_view lhs, std::string_view rhs) const noexcept {
        return string::iless(lhs, rhs);
    }
};

// ============================================================================
// Media Type (MIME Type)
// ============================================================================

/**
 * @brief MIME media type representation
 *
 * Represents a media type as defined in RFC 2045 and RFC 2616.
 * Format: type/subtype[; param=value]*
 *
 * Examples:
 *   text/html
 *   text/html; charset=utf-8
 *   application/json
 *   multipart/form-data; boundary=----WebKitFormBoundary
 */
class media_type {
public:
    /// Parameter map type
    using parameter_map = std::map<std::string, std::string, case_insensitive_less>;

    /// Default constructor (empty type)
    media_type() = default;

    /**
     * @brief Construct from type and subtype
     */
    media_type(std::string type, std::string subtype);

    /**
     * @brief Parse from Content-Type header value
     */
    [[nodiscard]] static Result<media_type> parse(std::string_view content_type);

    /**
     * @brief Parse from Content-Type header (throws on error)
     */
    [[nodiscard]] static media_type parse_throw(std::string_view content_type);

    /**
     * @brief Try to parse, returns nullopt on failure
     */
    [[nodiscard]] static std::optional<media_type> try_parse(std::string_view content_type) noexcept;

    // =========================================================================
    // Factory functions for common types
    // =========================================================================

    [[nodiscard]] static media_type text_html();
    [[nodiscard]] static media_type text_plain();
    [[nodiscard]] static media_type text_css();
    [[nodiscard]] static media_type text_javascript();
    [[nodiscard]] static media_type application_json();
    [[nodiscard]] static media_type application_xml();
    [[nodiscard]] static media_type application_javascript();
    [[nodiscard]] static media_type application_octet_stream();
    [[nodiscard]] static media_type form_urlencoded();
    [[nodiscard]] static media_type multipart_form_data();

    // =========================================================================
    // Component access
    // =========================================================================

    [[nodiscard]] const std::string& type() const noexcept { return type_; }
    [[nodiscard]] const std::string& subtype() const noexcept { return subtype_; }
    [[nodiscard]] std::string type_and_subtype() const;
    [[nodiscard]] bool valid() const noexcept { return !type_.empty() && !subtype_.empty(); }
    [[nodiscard]] bool empty() const noexcept { return type_.empty() && subtype_.empty(); }

    // =========================================================================
    // Parameters
    // =========================================================================

    [[nodiscard]] std::optional<std::string> parameter(std::string_view name) const noexcept;
    void set_parameter(std::string name, std::string value);
    bool remove_parameter(std::string_view name);
    [[nodiscard]] bool has_parameter(std::string_view name) const noexcept;
    [[nodiscard]] const parameter_map& parameters() const noexcept { return parameters_; }

    // =========================================================================
    // Common parameter shortcuts
    // =========================================================================

    [[nodiscard]] std::string charset(std::string_view default_charset = "utf-8") const noexcept;
    void set_charset(std::string charset);
    [[nodiscard]] std::optional<std::string> boundary() const noexcept;
    void set_boundary(std::string boundary);

    // =========================================================================
    // Type checking
    // =========================================================================

    [[nodiscard]] bool is_text() const noexcept;
    [[nodiscard]] bool is_application() const noexcept;
    [[nodiscard]] bool is_multipart() const noexcept;
    [[nodiscard]] bool is_image() const noexcept;
    [[nodiscard]] bool is_audio() const noexcept;
    [[nodiscard]] bool is_video() const noexcept;
    [[nodiscard]] bool is_html() const noexcept;
    [[nodiscard]] bool is_json() const noexcept;
    [[nodiscard]] bool is_xml() const noexcept;
    [[nodiscard]] bool is_form_urlencoded() const noexcept;
    [[nodiscard]] bool is_multipart_form_data() const noexcept;

    /**
     * @brief Check if this type matches a pattern (with wildcards)
     *
     * Supports wildcards:
     *   - star-slash-star matches any type
     *   - text-slash-star matches any text subtype
     *
     * Example:
     *   @code
     *   media_type mt("text", "html");
     *   mt.matches("text/star");  // true
     *   @endcode
     */
    [[nodiscard]] bool matches(std::string_view pattern) const noexcept;

    // =========================================================================
    // Conversion
    // =========================================================================

    [[nodiscard]] std::string to_string() const;

    // =========================================================================
    // Comparison
    // =========================================================================

    bool operator==(const media_type& other) const noexcept;
    bool operator!=(const media_type& other) const noexcept { return !(*this == other); }

private:
    std::string type_;
    std::string subtype_;
    parameter_map parameters_;
};

// ============================================================================
// Content-Type Utilities
// ============================================================================

/**
 * @brief Parse Content-Type header value
 */
[[nodiscard]] Result<media_type> parse_content_type(std::string_view content_type);

/**
 * @brief Extract charset from Content-Type header
 */
[[nodiscard]] std::string extract_charset(
    std::string_view content_type,
    std::string_view default_charset = "utf-8"
) noexcept;

/**
 * @brief Extract MIME type (type/subtype) from Content-Type header
 */
[[nodiscard]] std::string extract_mime_type(std::string_view content_type);

/**
 * @brief Check if Content-Type matches a pattern
 */
[[nodiscard]] bool content_type_matches(
    std::string_view content_type,
    std::string_view pattern
) noexcept;

// ============================================================================
// MIME Type Constants
// ============================================================================

namespace media_types {

// Text types
inline constexpr std::string_view text_html = "text/html";
inline constexpr std::string_view text_plain = "text/plain";
inline constexpr std::string_view text_css = "text/css";
inline constexpr std::string_view text_javascript = "text/javascript";
inline constexpr std::string_view text_xml = "text/xml";
inline constexpr std::string_view text_csv = "text/csv";

// Application types
inline constexpr std::string_view application_json = "application/json";
inline constexpr std::string_view application_xml = "application/xml";
inline constexpr std::string_view application_javascript = "application/javascript";
inline constexpr std::string_view application_pdf = "application/pdf";
inline constexpr std::string_view application_zip = "application/zip";
inline constexpr std::string_view application_octet_stream = "application/octet-stream";
inline constexpr std::string_view application_form_urlencoded = "application/x-www-form-urlencoded";
inline constexpr std::string_view application_multipart_form_data = "multipart/form-data";

// Image types
inline constexpr std::string_view image_jpeg = "image/jpeg";
inline constexpr std::string_view image_png = "image/png";
inline constexpr std::string_view image_gif = "image/gif";
inline constexpr std::string_view image_svg_xml = "image/svg+xml";
inline constexpr std::string_view image_webp = "image/webp";
inline constexpr std::string_view image_icon = "image/x-icon";

// Audio types
inline constexpr std::string_view audio_mpeg = "audio/mpeg";
inline constexpr std::string_view audio_wav = "audio/wav";
inline constexpr std::string_view audio_ogg = "audio/ogg";

// Video types
inline constexpr std::string_view video_mp4 = "video/mp4";
inline constexpr std::string_view video_webm = "video/webm";
inline constexpr std::string_view video_ogg = "video/ogg";

// Common charsets
inline constexpr std::string_view charset_utf_8 = "UTF-8";
inline constexpr std::string_view charset_iso_8859_1 = "ISO-8859-1";
inline constexpr std::string_view charset_us_ascii = "US-ASCII";

} // namespace media_types

// ============================================================================
// File Extension Mapping
// ============================================================================

/**
 * @brief Get MIME type from file extension
 */
[[nodiscard]] std::string mime_type_from_extension(std::string_view extension);

/**
 * @brief Get file extension from MIME type
 */
[[nodiscard]] std::string extension_from_mime_type(std::string_view mime_type);

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_MEDIA_TYPE_HPP

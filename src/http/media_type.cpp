/**
 * @file media_type.cpp
 * @brief MIME Media Type implementation
 */

#include "mini_http/http/media_type.hpp"
#include "mini_http/core/string.hpp"

#include <cctype>

namespace mini_http {
namespace http {

// ============================================================================
// media_type Implementation
// ============================================================================

media_type::media_type(std::string type, std::string subtype)
    : type_(std::move(type))
    , subtype_(std::move(subtype)) {
    type_ = string::to_lower(type_);
    subtype_ = string::to_lower(subtype_);
}

Result<media_type> media_type::parse(std::string_view content_type) {
    auto result = try_parse(content_type);
    if (result) {
        return std::move(*result);
    }
    return fail<media_type>(error::code::bad_header_value);
}

media_type media_type::parse_throw(std::string_view content_type) {
    auto result = parse(content_type);
    if (!result) {
        throw std::runtime_error("Media type parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<media_type> media_type::try_parse(std::string_view content_type) noexcept {
    content_type = string::trim(content_type);

    if (content_type.empty()) {
        return std::nullopt;
    }

    std::size_t slash = content_type.find('/');
    if (slash == std::string_view::npos || slash == 0) {
        return std::nullopt;
    }

    std::string type = string::to_lower(std::string(string::trim(content_type.substr(0, slash))));

    // Validate type
    for (char c : type) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_' && c != '.') {
            return std::nullopt;
        }
    }

    std::size_t param_start = content_type.find(';', slash);
    std::string_view subtype_part;

    if (param_start == std::string_view::npos) {
        subtype_part = content_type.substr(slash + 1);
    } else {
        subtype_part = content_type.substr(slash + 1, param_start - slash - 1);
    }

    std::string subtype = string::to_lower(std::string(string::trim(subtype_part)));

    if (subtype.empty()) {
        return std::nullopt;
    }

    // Validate subtype
    for (char c : subtype) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_' && c != '+' && c != '.') {
            return std::nullopt;
        }
    }

    media_type mt(std::move(type), std::move(subtype));

    // Parse parameters
    while (param_start != std::string_view::npos) {
        ++param_start;
        std::size_t next_param = content_type.find(';', param_start);

        std::string_view param_str;
        if (next_param == std::string_view::npos) {
            param_str = content_type.substr(param_start);
        } else {
            param_str = content_type.substr(param_start, next_param - param_start);
        }

        param_str = string::trim(param_str);
        if (!param_str.empty()) {
            std::size_t eq = param_str.find('=');
            if (eq != std::string_view::npos && eq > 0) {
                std::string param_name = string::to_lower(std::string(string::trim(param_str.substr(0, eq))));
                std::string_view param_value = string::trim(param_str.substr(eq + 1));

                std::string value;
                if (param_value.size() >= 2 && param_value.front() == '"' && param_value.back() == '"') {
                    value = param_value.substr(1, param_value.size() - 2);
                } else {
                    value = std::string(param_value);
                }

                mt.parameters_.emplace(std::move(param_name), std::move(value));
            }
        }

        param_start = next_param;
    }

    return mt;
}

// ============================================================================
// Factory Functions
// ============================================================================

media_type media_type::text_html() { return media_type("text", "html"); }
media_type media_type::text_plain() { return media_type("text", "plain"); }
media_type media_type::text_css() { return media_type("text", "css"); }
media_type media_type::text_javascript() { return media_type("text", "javascript"); }
media_type media_type::application_json() { return media_type("application", "json"); }
media_type media_type::application_xml() { return media_type("application", "xml"); }
media_type media_type::application_javascript() { return media_type("application", "javascript"); }
media_type media_type::application_octet_stream() { return media_type("application", "octet-stream"); }
media_type media_type::form_urlencoded() { return media_type("application", "x-www-form-urlencoded"); }
media_type media_type::multipart_form_data() { return media_type("multipart", "form-data"); }

// ============================================================================
// Component Access
// ============================================================================

std::string media_type::type_and_subtype() const {
    return type_ + "/" + subtype_;
}

// ============================================================================
// Parameters
// ============================================================================

std::optional<std::string> media_type::parameter(std::string_view name) const noexcept {
    for (const auto& [key, value] : parameters_) {
        if (string::iequals(key, name)) {
            return value;
        }
    }
    return std::nullopt;
}

void media_type::set_parameter(std::string name, std::string value) {
    name = string::to_lower(name);
    parameters_[std::move(name)] = std::move(value);
}

bool media_type::remove_parameter(std::string_view name) {
    for (auto it = parameters_.begin(); it != parameters_.end(); ++it) {
        if (string::iequals(it->first, name)) {
            parameters_.erase(it);
            return true;
        }
    }
    return false;
}

bool media_type::has_parameter(std::string_view name) const noexcept {
    return parameter(name).has_value();
}

// ============================================================================
// Common Parameter Shortcuts
// ============================================================================

std::string media_type::charset(std::string_view default_charset) const noexcept {
    auto c = parameter("charset");
    return c.value_or(std::string(default_charset));
}

void media_type::set_charset(std::string charset) {
    set_parameter("charset", std::move(charset));
}

std::optional<std::string> media_type::boundary() const noexcept {
    return parameter("boundary");
}

void media_type::set_boundary(std::string boundary) {
    set_parameter("boundary", std::move(boundary));
}

// ============================================================================
// Type Checking
// ============================================================================

bool media_type::is_text() const noexcept { return type_ == "text"; }
bool media_type::is_application() const noexcept { return type_ == "application"; }
bool media_type::is_multipart() const noexcept { return type_ == "multipart"; }
bool media_type::is_image() const noexcept { return type_ == "image"; }
bool media_type::is_audio() const noexcept { return type_ == "audio"; }
bool media_type::is_video() const noexcept { return type_ == "video"; }

bool media_type::is_html() const noexcept {
    return type_ == "text" && subtype_ == "html";
}

bool media_type::is_json() const noexcept {
    return type_ == "application" && subtype_ == "json";
}

bool media_type::is_xml() const noexcept {
    return (type_ == "application" && subtype_ == "xml") ||
           (type_ == "text" && subtype_ == "xml");
}

bool media_type::is_form_urlencoded() const noexcept {
    return type_ == "application" && subtype_ == "x-www-form-urlencoded";
}

bool media_type::is_multipart_form_data() const noexcept {
    return type_ == "multipart" && subtype_ == "form-data";
}

bool media_type::matches(std::string_view pattern) const noexcept {
    pattern = string::trim(pattern);

    if (pattern == "*/*") {
        return true;
    }

    std::size_t slash = pattern.find('/');
    if (slash == std::string_view::npos) {
        return false;
    }

    std::string_view pattern_type = string::trim(pattern.substr(0, slash));
    std::string_view pattern_subtype = string::trim(pattern.substr(slash + 1));

    if (pattern_type != "*" && !string::iequals(pattern_type, type_)) {
        return false;
    }

    if (pattern_subtype != "*" && !string::iequals(pattern_subtype, subtype_)) {
        return false;
    }

    return true;
}

// ============================================================================
// Conversion
// ============================================================================

std::string media_type::to_string() const {
    std::string result = type_ + "/" + subtype_;

    for (const auto& [name, value] : parameters_) {
        result += "; ";
        result += name;
        result += "=\"";
        for (char c : value) {
            if (c == '\\' || c == '"') {
                result += '\\';
            }
            result += c;
        }
        result += "\"";
    }

    return result;
}

// ============================================================================
// Comparison
// ============================================================================

bool media_type::operator==(const media_type& other) const noexcept {
    if (!string::iequals(type_, other.type_) || !string::iequals(subtype_, other.subtype_)) {
        return false;
    }

    if (parameters_.size() != other.parameters_.size()) {
        return false;
    }

    for (const auto& [key, value] : parameters_) {
        auto other_value = other.parameter(key);
        if (!other_value || !string::iequals(value, *other_value)) {
            return false;
        }
    }

    return true;
}

// ============================================================================
// Content-Type Utilities
// ============================================================================

Result<media_type> parse_content_type(std::string_view content_type) {
    return media_type::parse(content_type);
}

std::string extract_charset(std::string_view content_type, std::string_view default_charset) noexcept {
    auto mt = media_type::try_parse(content_type);
    if (mt) {
        return mt->charset(default_charset);
    }
    return std::string(default_charset);
}

std::string extract_mime_type(std::string_view content_type) {
    auto mt = media_type::try_parse(content_type);
    if (mt) {
        return mt->type_and_subtype();
    }
    return {};
}

bool content_type_matches(std::string_view content_type, std::string_view pattern) noexcept {
    auto mt = media_type::try_parse(content_type);
    if (mt) {
        return mt->matches(pattern);
    }
    return false;
}

// ============================================================================
// File Extension to MIME Type Mapping
// ============================================================================

namespace {

const std::map<std::string, std::string, case_insensitive_less>& get_extension_map() {
    static const std::map<std::string, std::string, case_insensitive_less> extensions = {
        // Text
        {".html", "text/html"},
        {".htm", "text/html"},
        {".css", "text/css"},
        {".js", "application/javascript"},
        {".mjs", "application/javascript"},
        {".json", "application/json"},
        {".xml", "application/xml"},
        {".txt", "text/plain"},
        {".csv", "text/csv"},
        {".md", "text/markdown"},

        // Images
        {".jpg", "image/jpeg"},
        {".jpeg", "image/jpeg"},
        {".png", "image/png"},
        {".gif", "image/gif"},
        {".svg", "image/svg+xml"},
        {".webp", "image/webp"},
        {".ico", "image/x-icon"},
        {".bmp", "image/bmp"},
        {".tiff", "image/tiff"},
        {".tif", "image/tiff"},

        // Audio
        {".mp3", "audio/mpeg"},
        {".wav", "audio/wav"},
        {".ogg", "audio/ogg"},
        {".m4a", "audio/mp4"},
        {".flac", "audio/flac"},

        // Video
        {".mp4", "video/mp4"},
        {".webm", "video/webm"},
        {".ogv", "video/ogg"},
        {".avi", "video/x-msvideo"},
        {".mov", "video/quicktime"},
        {".mkv", "video/x-matroska"},

        // Application
        {".pdf", "application/pdf"},
        {".doc", "application/msword"},
        {".docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document"},
        {".xls", "application/vnd.ms-excel"},
        {".xlsx", "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"},
        {".ppt", "application/vnd.ms-powerpoint"},
        {".pptx", "application/vnd.openxmlformats-officedocument.presentationml.presentation"},
        {".zip", "application/zip"},
        {".tar", "application/x-tar"},
        {".gz", "application/gzip"},
        {".bz2", "application/x-bzip2"},
        {".7z", "application/x-7z-compressed"},
        {".rar", "application/vnd.rar"},

        // Fonts
        {".woff", "font/woff"},
        {".woff2", "font/woff2"},
        {".ttf", "font/ttf"},
        {".otf", "font/otf"},
        {".eot", "application/vnd.ms-fontobject"},

        // Other
        {".bin", "application/octet-stream"},
        {".exe", "application/octet-stream"},
        {".dll", "application/octet-stream"},
        {".so", "application/octet-stream"},
        {".dylib", "application/octet-stream"},
    };
    return extensions;
}

} // anonymous namespace

std::string mime_type_from_extension(std::string_view extension) {
    std::string ext;
    if (!extension.empty() && extension[0] != '.') {
        ext = ".";
        ext += extension;
    } else {
        ext = extension;
    }

    const auto& map = get_extension_map();
    auto it = map.find(ext);
    if (it != map.end()) {
        return it->second;
    }

    return "application/octet-stream";
}

std::string extension_from_mime_type(std::string_view mime_type) {
    std::size_t semicolon = mime_type.find(';');
    if (semicolon != std::string_view::npos) {
        mime_type = mime_type.substr(0, semicolon);
    }
    mime_type = string::trim(mime_type);

    const auto& map = get_extension_map();
    for (const auto& [ext, type] : map) {
        if (string::iequals(type, mime_type)) {
            return ext;
        }
    }

    return {};
}

} // namespace http
} // namespace mini_http

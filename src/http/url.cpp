/**
 * @file url.cpp
 * @brief URL parsing and manipulation implementation
 */

#include "mini_http/http/url.hpp"
#include "mini_http/core/string.hpp"

#include <cctype>

namespace mini_http {
namespace http {

// ============================================================================
// URL Encoding/Decoding
// ============================================================================

namespace {

/**
 * @brief Check if a character is unreserved (can be used as-is in URL)
 */
[[nodiscard]] bool is_unreserved(char c) noexcept {
    return std::isalnum(static_cast<unsigned char>(c)) ||
           c == '-' || c == '.' || c == '_' || c == '~';
}

/**
 * @brief Convert a hex character to its numeric value
 */
[[nodiscard]] std::optional<int> hex_to_int(char c) noexcept {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return std::nullopt;
}

/**
 * @brief Convert a nibble to a hex character
 */
[[nodiscard]] char int_to_hex(int nibble) noexcept {
    return static_cast<char>(nibble < 10 ? '0' + nibble : 'A' + nibble - 10);
}

} // anonymous namespace

std::string url_encode(std::string_view input, bool encode_slash) {
    std::string result;
    result.reserve(input.size() * 3);

    for (char c : input) {
        if (is_unreserved(c)) {
            result += c;
        } else if (c == '/' && !encode_slash) {
            result += c;
        } else {
            result += '%';
            result += int_to_hex(static_cast<unsigned char>(c) >> 4);
            result += int_to_hex(static_cast<unsigned char>(c) & 0x0F);
        }
    }

    return result;
}

Result<std::string> url_decode(std::string_view input) {
    std::string result;
    result.reserve(input.size());

    for (std::size_t i = 0; i < input.size(); ++i) {
        char c = input[i];

        if (c == '%') {
            if (i + 2 >= input.size()) {
                return fail<std::string>(error::code::bad_target);
            }

            auto h1 = hex_to_int(input[i + 1]);
            auto h2 = hex_to_int(input[i + 2]);

            if (!h1 || !h2) {
                return fail<std::string>(error::code::bad_target);
            }

            result += static_cast<char>((*h1 << 4) | *h2);
            i += 2;
        } else if (c == '+') {
            result += ' ';
        } else {
            result += c;
        }
    }

    return result;
}

std::string url_decode_throw(std::string_view input) {
    auto result = url_decode(input);
    if (!result) {
        throw std::runtime_error("URL decode failed: " + result.error().message());
    }
    return *result;
}

// ============================================================================
// query_params
// ============================================================================

query_params::query_params(std::string_view query_string) {
    parse(query_string);
}

std::optional<std::string> query_params::get(std::string_view key) const noexcept {
    for (const auto& param : params_) {
        if (param.key == key) {
            return param.value;
        }
    }
    return std::nullopt;
}

std::vector<std::string> query_params::get_all(std::string_view key) const {
    std::vector<std::string> values;
    for (const auto& param : params_) {
        if (param.key == key) {
            values.push_back(param.value);
        }
    }
    return values;
}

bool query_params::contains(std::string_view key) const noexcept {
    for (const auto& param : params_) {
        if (param.key == key) {
            return true;
        }
    }
    return false;
}

query_params::size_type query_params::count(std::string_view key) const noexcept {
    size_type n = 0;
    for (const auto& param : params_) {
        if (param.key == key) {
            ++n;
        }
    }
    return n;
}

void query_params::add(std::string key, std::string value) {
    params_.push_back({std::move(key), std::move(value)});
}

void query_params::set(std::string key, std::string value) {
    erase(key);
    add(std::move(key), std::move(value));
}

query_params::size_type query_params::erase(std::string_view key) {
    size_type count = 0;
    auto it = params_.begin();
    while (it != params_.end()) {
        if (it->key == key) {
            it = params_.erase(it);
            ++count;
        } else {
            ++it;
        }
    }
    return count;
}

void query_params::clear() noexcept {
    params_.clear();
}

std::string query_params::to_string() const {
    if (params_.empty()) {
        return {};
    }

    std::string result;
    bool first = true;

    for (const auto& param : params_) {
        if (!first) {
            result += '&';
        }
        first = false;

        result += url_encode(param.key);
        result += '=';
        if (!param.value.empty()) {
            result += url_encode(param.value);
        }
    }

    return result;
}

void query_params::parse(std::string_view query_string) {
    params_.clear();

    if (!query_string.empty() && query_string[0] == '?') {
        query_string = query_string.substr(1);
    }

    if (query_string.empty()) {
        return;
    }

    std::size_t start = 0;
    while (start < query_string.size()) {
        std::size_t end = query_string.find('&', start);
        if (end == std::string_view::npos) {
            end = query_string.size();
        }

        std::string_view pair = query_string.substr(start, end - start);
        if (!pair.empty()) {
            std::size_t eq = pair.find('=');
            std::string key, value;

            if (eq == std::string_view::npos) {
                key = url_decode_throw(pair);
            } else {
                key = url_decode_throw(pair.substr(0, eq));
                if (eq + 1 < pair.size()) {
                    value = url_decode_throw(pair.substr(eq + 1));
                }
            }

            params_.push_back({std::move(key), std::move(value)});
        }

        start = end + 1;
    }
}

// ============================================================================
// url
// ============================================================================

url::url(std::string_view url_string) {
    auto result = parse(url_string);
    if (result) {
        *this = std::move(*result);
    }
}

Result<url> url::parse(std::string_view url_string) {
    url u;
    std::size_t pos = 0;

    // Skip leading whitespace
    while (pos < url_string.size() && std::isspace(static_cast<unsigned char>(url_string[pos]))) {
        ++pos;
    }

    // Check for scheme (absolute URL)
    std::size_t colon = url_string.find("://", pos);
    if (colon != std::string_view::npos && colon > pos) {
        bool valid_scheme = true;
        for (std::size_t i = pos; i < colon; ++i) {
            char c = url_string[i];
            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '+' && c != '-' && c != '.') {
                valid_scheme = false;
                break;
            }
        }

        if (valid_scheme) {
            u.scheme_ = string::to_lower(std::string(url_string.substr(pos, colon - pos)));
            pos = colon + 3;

            // Parse authority (userinfo@host:port)
            std::size_t authority_end = url_string.find_first_of("/?#", pos);
            if (authority_end == std::string_view::npos) {
                authority_end = url_string.size();
            }

            std::string_view authority = url_string.substr(pos, authority_end - pos);

            // Check for userinfo
            std::size_t at_pos = authority.find('@');
            if (at_pos != std::string_view::npos) {
                u.userinfo_ = std::string(authority.substr(0, at_pos));
                authority = authority.substr(at_pos + 1);
            }

            std::string_view host_port = authority;
            if (!host_port.empty() && host_port[0] == '[') {
                // IPv6 address
                std::size_t bracket_end = host_port.find(']');
                if (bracket_end != std::string_view::npos) {
                    u.host_ = std::string(host_port.substr(0, bracket_end + 1));
                    host_port = host_port.substr(bracket_end + 1);

                    if (!host_port.empty() && host_port[0] == ':') {
                        std::string port_str(host_port.substr(1));
                        try {
                            u.port_ = static_cast<std::uint16_t>(std::stoul(port_str));
                        } catch (...) {}
                    }
                }
            } else {
                std::size_t colon_pos = host_port.find(':');
                if (colon_pos != std::string_view::npos) {
                    u.host_ = std::string(host_port.substr(0, colon_pos));
                    std::string port_str(host_port.substr(colon_pos + 1));
                    try {
                        u.port_ = static_cast<std::uint16_t>(std::stoul(port_str));
                    } catch (...) {}
                } else {
                    u.host_ = std::string(host_port);
                }
            }

            pos = authority_end;
        }
    }

    // Parse path
    std::size_t path_end = url_string.find_first_of("?#", pos);
    if (path_end == std::string_view::npos) {
        path_end = url_string.size();
    }

    u.path_ = std::string(url_string.substr(pos, path_end - pos));
    if (u.path_.empty()) {
        u.path_ = "/";
    }

    pos = path_end;

    // Parse query
    if (pos < url_string.size() && url_string[pos] == '?') {
        ++pos;
        std::size_t query_end = url_string.find('#', pos);
        if (query_end == std::string_view::npos) {
            query_end = url_string.size();
        }

        u.query_ = std::string(url_string.substr(pos, query_end - pos));
        u.parse_query_params();
        pos = query_end;
    }

    // Parse fragment
    if (pos < url_string.size() && url_string[pos] == '#') {
        ++pos;
        u.fragment_ = std::string(url_string.substr(pos));
    }

    return u;
}

url url::make(std::string scheme, std::string host, std::string path,
             std::uint16_t port, std::string userinfo) {
    url u;
    u.scheme_ = std::move(scheme);
    u.host_ = std::move(host);
    u.path_ = path.empty() ? "/" : std::move(path);
    u.port_ = port;
    u.userinfo_ = std::move(userinfo);
    return u;
}

std::uint16_t url::effective_port() const noexcept {
    if (port_ != 0) {
        return port_;
    }
    return default_port_for_scheme(scheme_);
}

bool url::empty() const noexcept {
    return scheme_.empty() && host_.empty() && path_.empty() &&
           query_.empty() && fragment_.empty();
}

void url::path(std::string p) {
    path_ = std::move(p);
    if (path_.empty()) {
        path_ = "/";
    }
}

void url::query(std::string q) {
    query_ = std::move(q);
    parse_query_params();
}

void url::query_params(class query_params qp) {
    query_params_ = std::move(qp);
    query_ = query_params_.to_string();
}

std::string url::to_string() const {
    std::string result;

    if (!scheme_.empty()) {
        result += scheme_;
        result += "://";

        if (!userinfo_.empty()) {
            result += userinfo_;
            result += '@';
        }

        result += host_;

        if (port_ != 0 && port_ != default_port_for_scheme(scheme_)) {
            result += ':';
            result += std::to_string(port_);
        }
    }

    result += path_;

    if (!query_.empty()) {
        result += '?';
        result += query_;
    }

    if (!fragment_.empty()) {
        result += '#';
        result += fragment_;
    }

    return result;
}

std::string url::request_target() const {
    std::string result = path_;

    if (!query_.empty()) {
        result += '?';
        result += query_;
    }

    return result;
}

void url::normalize_path() {
    if (path_.empty()) {
        path_ = "/";
        return;
    }

    std::vector<std::string> segments;
    std::string segment;

    for (std::size_t i = 0; i < path_.size(); ++i) {
        char c = path_[i];

        if (c == '/') {
            if (!segment.empty()) {
                segments.push_back(std::move(segment));
                segment.clear();
            }
        } else {
            segment += c;
        }
    }

    if (!segment.empty()) {
        segments.push_back(std::move(segment));
    }

    std::vector<std::string> result_segments;
    for (const auto& seg : segments) {
        if (seg == ".") {
            // Skip
        } else if (seg == "..") {
            if (!result_segments.empty()) {
                result_segments.pop_back();
            }
        } else {
            result_segments.push_back(seg);
        }
    }

    std::string new_path = "/";
    for (std::size_t i = 0; i < result_segments.size(); ++i) {
        if (i > 0) {
            new_path += '/';
        }
        new_path += result_segments[i];
    }

    if (path_.size() > 1 && path_.back() == '/' && new_path.back() != '/') {
        new_path += '/';
    }

    path_ = std::move(new_path);
}

void url::append_path(std::string_view component) {
    if (path_.empty() || path_.back() != '/') {
        path_ += '/';
    }

    path_ += url_encode(component, false);
}

url url::join(std::string_view relative) const {
    auto rel_result = parse(relative);
    if (!rel_result) {
        return *this;
    }

    url rel = std::move(*rel_result);

    // If relative URL has scheme, return it as-is
    if (rel.is_absolute()) {
        return rel;
    }

    // Create result based on this URL
    url result = *this;
    result.fragment_ = rel.fragment_;
    result.query_.clear();
    result.query_params_.clear();

    if (rel.host_.empty() && rel.path_.empty() && rel.query_.empty()) {
        // Only fragment changed
        return result;
    }

    result.query_ = rel.query_;
    result.query_params_ = rel.query_params_;

    if (!rel.host_.empty()) {
        // Has authority, use it
        result.host_ = rel.host_;
        result.port_ = rel.port_;
        result.userinfo_ = rel.userinfo_;
        result.path_ = rel.path_;
        result.normalize_path();
        return result;
    }

    if (!rel.path_.empty()) {
        if (rel.path_[0] == '/') {
            // Absolute path
            result.path_ = rel.path_;
        } else {
            // Relative path - append to current path
            std::size_t last_slash = result.path_.rfind('/');
            if (last_slash != std::string::npos) {
                result.path_ = result.path_.substr(0, last_slash + 1);
            } else {
                result.path_ = "/";
            }

            result.path_ += rel.path_;
        }
        result.normalize_path();
    }

    return result;
}

bool url::operator==(const url& other) const {
    return scheme_ == other.scheme_ &&
           userinfo_ == other.userinfo_ &&
           host_ == other.host_ &&
           port_ == other.port_ &&
           path_ == other.path_ &&
           query_ == other.query_ &&
           fragment_ == other.fragment_;
}

void url::parse_query_params() {
    query_params_.parse(query_);
}

// ============================================================================
// Utility functions
// ============================================================================

std::vector<std::string> split_path(std::string_view path) {
    std::vector<std::string> segments;

    if (!path.empty() && path[0] == '/') {
        path = path.substr(1);
    }

    std::size_t start = 0;
    while (start < path.size()) {
        std::size_t end = path.find('/', start);
        if (end == std::string_view::npos) {
            end = path.size();
        }

        if (end > start) {
            segments.push_back(url_decode_throw(path.substr(start, end - start)));
        }

        start = end + 1;
    }

    return segments;
}

std::string join_path(const std::vector<std::string>& segments) {
    if (segments.empty()) {
        return "/";
    }

    std::string result;
    for (const auto& seg : segments) {
        result += '/';
        result += url_encode(seg, false);
    }

    return result;
}

std::string get_extension(std::string_view path) {
    std::size_t last_slash = path.rfind('/');
    std::string_view filename = (last_slash != std::string_view::npos)
        ? path.substr(last_slash + 1)
        : path;

    std::size_t last_dot = filename.rfind('.');
    if (last_dot == std::string_view::npos || last_dot == 0) {
        return {};
    }

    return std::string(filename.substr(last_dot));
}

std::string get_filename(std::string_view path) {
    std::size_t last_slash = path.rfind('/');
    if (last_slash == std::string_view::npos) {
        return url_decode_throw(path);
    }
    return url_decode_throw(path.substr(last_slash + 1));
}

std::string get_directory(std::string_view path) {
    std::size_t last_slash = path.rfind('/');
    if (last_slash == std::string_view::npos) {
        return "/";
    }
    return std::string(path.substr(0, last_slash + 1));
}

bool is_valid_scheme(std::string_view scheme) {
    if (scheme.empty()) {
        return false;
    }

    if (!std::isalpha(static_cast<unsigned char>(scheme[0]))) {
        return false;
    }

    for (std::size_t i = 1; i < scheme.size(); ++i) {
        char c = scheme[i];
        if (!std::isalnum(static_cast<unsigned char>(c)) &&
            c != '+' && c != '-' && c != '.') {
            return false;
        }
    }

    return true;
}

std::uint16_t default_port_for_scheme(std::string_view scheme) {
    if (scheme == "http") return 80;
    if (scheme == "https") return 443;
    if (scheme == "ftp") return 21;
    if (scheme == "ssh") return 22;
    if (scheme == "telnet") return 23;
    if (scheme == "smtp") return 25;
    if (scheme == "ws") return 80;
    if (scheme == "wss") return 443;
    return 0;
}

} // namespace http
} // namespace mini_http

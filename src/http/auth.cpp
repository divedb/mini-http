/**
 * @file auth.cpp
 * @brief HTTP Authentication implementation (Basic Auth + Base64)
 */

#include "mini_http/http/auth.hpp"
#include "mini_http/core/string.hpp"

#include <cctype>

namespace mini_http {
namespace http {

// ============================================================================
// Base64 Constants
// ============================================================================

namespace {

// Base64 encoding table
constexpr char base64_table[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

// Base64 decoding table (initialized on first use)
constexpr int base64_decode_table_init[] = {
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 0-15
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 16-31
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 62, -1, -1, -1, 63,  // 32-47  ('+' = 62, '/' = 63)
    52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1, -1, -1, -1, -1, -1,  // 48-63  ('0'-'9')
    -1,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14,  // 64-79  ('A'-'O')
    15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, -1, -1, -1, -1, -1,  // 80-95  ('P'-'Z')
    -1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,  // 96-111 ('a'-'o')
    41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, -1, -1, -1, -1, -1,  // 112-127 ('p'-'z')
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 128-143
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 144-159
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 160-175
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 176-191
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 192-207
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 208-223
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 224-239
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1   // 240-255
};

int base64_decode_char(unsigned char c) noexcept {
    return base64_decode_table_init[c];
}

} // anonymous namespace

// ============================================================================
// Base64 Encoding
// ============================================================================

std::string base64_encode(const void* data, std::size_t size) {
    const auto* bytes = static_cast<const unsigned char*>(data);
    std::string result;
    result.reserve((size + 2) / 3 * 4);

    std::size_t i = 0;
    while (i < size) {
        // First 6 bits of byte 0
        unsigned char b0 = bytes[i++];
        result += base64_table[b0 >> 2];

        if (i < size) {
            // Last 2 bits of byte 0 + first 4 bits of byte 1
            unsigned char b1 = bytes[i++];
            result += base64_table[((b0 & 0x03) << 4) | (b1 >> 4)];

            if (i < size) {
                // Last 4 bits of byte 1 + first 2 bits of byte 2
                unsigned char b2 = bytes[i++];
                result += base64_table[((b1 & 0x0F) << 2) | (b2 >> 6)];
                result += base64_table[b2 & 0x3F];
            } else {
                // Last 4 bits of byte 1 (padded)
                result += base64_table[(b1 & 0x0F) << 2];
                result += '=';
            }
        } else {
            // Last 2 bits of byte 0 (padded)
            result += base64_table[(b0 & 0x03) << 4];
            result += '=';
            result += '=';
        }
    }

    return result;
}

std::string base64_encode(std::string_view data) {
    return base64_encode(data.data(), data.size());
}

// ============================================================================
// Base64 Decoding
// ============================================================================

Result<std::string> base64_decode(std::string_view encoded) {
    auto result = try_base64_decode(encoded);
    if (result) {
        return std::move(*result);
    }
    return fail<std::string>(error::code::bad_header_value);
}

std::string base64_decode_throw(std::string_view encoded) {
    auto result = base64_decode(encoded);
    if (!result) {
        throw std::runtime_error("Base64 decode failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<std::string> try_base64_decode(std::string_view encoded) noexcept {
    // Remove whitespace
    std::string clean;
    for (char c : encoded) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            clean += c;
        }
    }

    // Empty string decodes to empty string
    if (clean.empty()) {
        return "";
    }

    // Check length (must be multiple of 4)
    if (clean.size() % 4 != 0) {
        return std::nullopt;
    }

    std::string result;
    result.reserve(clean.size() * 3 / 4);

    for (std::size_t i = 0; i < clean.size(); i += 4) {
        int v0 = base64_decode_char(static_cast<unsigned char>(clean[i]));
        int v1 = base64_decode_char(static_cast<unsigned char>(clean[i + 1]));

        if (v0 < 0 || v1 < 0) {
            return std::nullopt;
        }

        // First byte
        result += static_cast<char>((v0 << 2) | (v1 >> 4));

        if (clean[i + 2] != '=') {
            int v2 = base64_decode_char(static_cast<unsigned char>(clean[i + 2]));
            if (v2 < 0) {
                return std::nullopt;
            }

            // Second byte
            result += static_cast<char>((v1 << 4) | (v2 >> 2));

            if (clean[i + 3] != '=') {
                int v3 = base64_decode_char(static_cast<unsigned char>(clean[i + 3]));
                if (v3 < 0) {
                    return std::nullopt;
                }

                // Third byte
                result += static_cast<char>((v2 << 6) | v3);
            }
        }
    }

    return result;
}

bool is_valid_base64(std::string_view str) noexcept {
    return try_base64_decode(str).has_value();
}

// ============================================================================
// Authorization Header Parsing
// ============================================================================

auth_scheme parse_auth_scheme(std::string_view header_value) noexcept {
    // Trim whitespace
    header_value = string::trim(header_value);

    if (header_value.empty()) {
        return auth_scheme::none;
    }

    // Find the space after the scheme name
    std::size_t space = header_value.find(' ');
    std::string_view scheme_str = (space != std::string_view::npos)
        ? header_value.substr(0, space)
        : header_value;

    // Compare case-insensitively
    if (string::iequals(scheme_str, "Basic")) {
        return auth_scheme::basic;
    }
    if (string::iequals(scheme_str, "Bearer")) {
        return auth_scheme::bearer;
    }
    if (string::iequals(scheme_str, "Digest")) {
        return auth_scheme::digest;
    }

    return auth_scheme::other;
}

Result<basic_credentials> parse_basic_auth(std::string_view header_value) {
    auto result = try_parse_basic_auth(header_value);
    if (result) {
        return std::move(*result);
    }
    return fail<basic_credentials>(error::code::bad_header_value);
}

basic_credentials parse_basic_auth_throw(std::string_view header_value) {
    auto result = parse_basic_auth(header_value);
    if (!result) {
        throw std::runtime_error("Basic auth parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<basic_credentials> try_parse_basic_auth(std::string_view header_value) noexcept {
    // Trim whitespace
    header_value = string::trim(header_value);

    // Check for "Basic " prefix
    if (!string::istarts_with(header_value, "Basic ")) {
        return std::nullopt;
    }

    // Get the Base64 part
    std::string_view b64_part = string::trim(header_value.substr(6));

    if (b64_part.empty()) {
        return std::nullopt;
    }

    // Decode Base64
    auto decoded = try_base64_decode(b64_part);
    if (!decoded) {
        return std::nullopt;
    }

    // Find the colon separator
    std::size_t colon = decoded->find(':');
    if (colon == std::string::npos) {
        return std::nullopt;
    }

    basic_credentials creds;
    creds.username = decoded->substr(0, colon);
    creds.password = decoded->substr(colon + 1);

    return creds;
}

std::string make_basic_auth(std::string_view username, std::string_view password) {
    std::string combined;
    combined.reserve(username.size() + 1 + password.size());
    combined += username;
    combined += ':';
    combined += password;

    return "Basic " + base64_encode(combined);
}

std::string make_basic_auth(const basic_credentials& creds) {
    return make_basic_auth(creds.username, creds.password);
}

// ============================================================================
// WWW-Authenticate Header Generation
// ============================================================================

std::string make_www_authenticate(const auth_challenge& challenge) {
    std::string result;

    switch (challenge.scheme) {
        case auth_scheme::basic:
            result = "Basic ";
            break;
        case auth_scheme::bearer:
            result = "Bearer ";
            break;
        case auth_scheme::digest:
            result = "Digest ";
            break;
        default:
            result = "Basic ";
            break;
    }

    // Add realm (required)
    result += "realm=\"";
    result += quote_auth_value(challenge.realm);
    result += "\"";

    // Add charset for Basic
    if (challenge.scheme == auth_scheme::basic && !challenge.charset.empty()) {
        result += ", charset=\"";
        result += quote_auth_value(challenge.charset);
        result += "\"";
    }

    // Add stale for Digest
    if (challenge.scheme == auth_scheme::digest && challenge.stale) {
        result += ", stale=true";
    }

    return result;
}

std::string make_www_authenticate_basic(std::string_view realm) {
    auth_challenge challenge = auth_challenge::basic(std::string(realm));
    return make_www_authenticate(challenge);
}

// ============================================================================
// Utility Functions
// ============================================================================

bool needs_authentication(int status_code) noexcept {
    return status_code == 401;
}

std::optional<std::string> extract_bearer_token(std::string_view header_value) noexcept {
    // Trim whitespace
    header_value = string::trim(header_value);

    // Check for "Bearer " prefix
    if (!string::istarts_with(header_value, "Bearer ")) {
        return std::nullopt;
    }

    // Get the token part
    std::string_view token = string::trim(header_value.substr(7));

    if (token.empty()) {
        return std::nullopt;
    }

    return std::string(token);
}

std::string quote_auth_value(std::string_view str) {
    std::string result;
    result.reserve(str.size());

    for (char c : str) {
        if (c == '\\' || c == '"') {
            result += '\\';
        }
        result += c;
    }

    return result;
}

std::string unquote_auth_value(std::string_view str) {
    if (str.empty()) {
        return {};
    }

    // Remove surrounding quotes if present
    if (str.size() >= 2 && str.front() == '"' && str.back() == '"') {
        str = str.substr(1, str.size() - 2);
    }

    std::string result;
    result.reserve(str.size());

    bool escaped = false;
    for (char c : str) {
        if (escaped) {
            result += c;
            escaped = false;
        } else if (c == '\\') {
            escaped = true;
        } else {
            result += c;
        }
    }

    return result;
}

} // namespace http
} // namespace mini_http

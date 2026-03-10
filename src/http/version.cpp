/**
 * @file version.cpp
 * @brief HTTP version implementation
 */

#include "mini_http/http/version.hpp"

namespace mini_http {
namespace http {

std::string_view to_string(version v) noexcept {
    switch (v) {
        case version::http_1_0:
            return "HTTP/1.0";
        case version::http_1_1:
            return "HTTP/1.1";
        default:
            return "HTTP/1.0";  // Default to HTTP/1.0
    }
}

version parse_version(std::string_view s) noexcept {
    if (s == "HTTP/1.0") return version::http_1_0;
    if (s == "HTTP/1.1") return version::http_1_1;
    return version::unknown;
}

} // namespace http
} // namespace mini_http

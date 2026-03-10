/**
 * @file method.cpp
 * @brief HTTP method implementation
 */

#include "mini_http/http/method.hpp"

#include <optional>

namespace mini_http {
namespace http {

std::string_view to_string(method m) noexcept {
    switch (m) {
        case method::get:     return "GET";
        case method::head:    return "HEAD";
        case method::post:    return "POST";
        case method::put:     return "PUT";
        case method::del:     return "DELETE";
        case method::connect: return "CONNECT";
        case method::options: return "OPTIONS";
        case method::trace:   return "TRACE";
        case method::patch:   return "PATCH";
        default:              return "UNKNOWN";
    }
}

std::optional<method> parse_method(std::string_view s) noexcept {
    if (s == "GET")     return method::get;
    if (s == "HEAD")    return method::head;
    if (s == "POST")    return method::post;
    if (s == "PUT")     return method::put;
    if (s == "DELETE")  return method::del;
    if (s == "CONNECT") return method::connect;
    if (s == "OPTIONS") return method::options;
    if (s == "TRACE")   return method::trace;
    if (s == "PATCH")   return method::patch;
    return std::nullopt;
}

} // namespace http
} // namespace mini_http

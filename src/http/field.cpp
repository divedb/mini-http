/**
 * @file field.cpp
 * @brief HTTP header field implementation
 */

#include "mini_http/http/field.hpp"

#include "mini_http/core/string.hpp"

namespace mini_http {
namespace http {

std::string_view to_string(field f) noexcept {
    switch (f) {
        // General headers
        case field::cache_control:       return "Cache-Control";
        case field::connection:          return "Connection";
        case field::content_length:      return "Content-Length";
        case field::content_type:        return "Content-Type";
        case field::date:                return "Date";
        case field::pragma:              return "Pragma";
        case field::trailer:             return "Trailer";
        case field::transfer_encoding:   return "Transfer-Encoding";
        case field::upgrade:             return "Upgrade";
        case field::via:                 return "Via";
        case field::warning:             return "Warning";

        // Request headers
        case field::accept:              return "Accept";
        case field::accept_charset:      return "Accept-Charset";
        case field::accept_encoding:     return "Accept-Encoding";
        case field::accept_language:     return "Accept-Language";
        case field::authorization:       return "Authorization";
        case field::cookie:              return "Cookie";
        case field::expect:              return "Expect";
        case field::from:                return "From";
        case field::host:                return "Host";
        case field::if_match:            return "If-Match";
        case field::if_modified_since:   return "If-Modified-Since";
        case field::if_none_match:       return "If-None-Match";
        case field::if_range:            return "If-Range";
        case field::if_unmodified_since: return "If-Unmodified-Since";
        case field::max_forwards:        return "Max-Forwards";
        case field::proxy_authorization: return "Proxy-Authorization";
        case field::range:               return "Range";
        case field::referer:             return "Referer";
        case field::te:                  return "TE";
        case field::user_agent:          return "User-Agent";

        // Response headers
        case field::accept_ranges:       return "Accept-Ranges";
        case field::age:                 return "Age";
        case field::etag:                return "ETag";
        case field::location:            return "Location";
        case field::proxy_authenticate:  return "Proxy-Authenticate";
        case field::retry_after:         return "Retry-After";
        case field::server:              return "Server";
        case field::set_cookie:          return "Set-Cookie";
        case field::vary:                return "Vary";
        case field::www_authenticate:    return "WWW-Authenticate";

        // Entity headers
        case field::allow:               return "Allow";
        case field::content_disposition: return "Content-Disposition";
        case field::content_encoding:    return "Content-Encoding";
        case field::content_language:    return "Content-Language";
        case field::content_location:    return "Content-Location";
        case field::content_range:       return "Content-Range";
        case field::expires:             return "Expires";
        case field::last_modified:       return "Last-Modified";

        // Custom/Extension headers
        case field::x_forwarded_for:     return "X-Forwarded-For";
        case field::x_forwarded_proto:   return "X-Forwarded-Proto";
        case field::x_real_ip:           return "X-Real-IP";
        case field::x_request_id:        return "X-Request-ID";

        case field::unknown:
        default:
            return "Unknown";
    }
}

field parse_field(std::string_view name) noexcept {
    // General headers
    if (string::iequals(name, "Cache-Control"))       return field::cache_control;
    if (string::iequals(name, "Connection"))          return field::connection;
    if (string::iequals(name, "Content-Length"))      return field::content_length;
    if (string::iequals(name, "Content-Type"))        return field::content_type;
    if (string::iequals(name, "Date"))                return field::date;
    if (string::iequals(name, "Pragma"))              return field::pragma;
    if (string::iequals(name, "Trailer"))             return field::trailer;
    if (string::iequals(name, "Transfer-Encoding"))   return field::transfer_encoding;
    if (string::iequals(name, "Upgrade"))             return field::upgrade;
    if (string::iequals(name, "Via"))                 return field::via;
    if (string::iequals(name, "Warning"))             return field::warning;

    // Request headers
    if (string::iequals(name, "Accept"))              return field::accept;
    if (string::iequals(name, "Accept-Charset"))      return field::accept_charset;
    if (string::iequals(name, "Accept-Encoding"))     return field::accept_encoding;
    if (string::iequals(name, "Accept-Language"))     return field::accept_language;
    if (string::iequals(name, "Authorization"))       return field::authorization;
    if (string::iequals(name, "Cookie"))              return field::cookie;
    if (string::iequals(name, "Expect"))              return field::expect;
    if (string::iequals(name, "From"))                return field::from;
    if (string::iequals(name, "Host"))                return field::host;
    if (string::iequals(name, "If-Match"))            return field::if_match;
    if (string::iequals(name, "If-Modified-Since"))   return field::if_modified_since;
    if (string::iequals(name, "If-None-Match"))       return field::if_none_match;
    if (string::iequals(name, "If-Range"))            return field::if_range;
    if (string::iequals(name, "If-Unmodified-Since")) return field::if_unmodified_since;
    if (string::iequals(name, "Max-Forwards"))        return field::max_forwards;
    if (string::iequals(name, "Proxy-Authorization")) return field::proxy_authorization;
    if (string::iequals(name, "Range"))               return field::range;
    if (string::iequals(name, "Referer"))             return field::referer;
    if (string::iequals(name, "TE"))                  return field::te;
    if (string::iequals(name, "User-Agent"))          return field::user_agent;

    // Response headers
    if (string::iequals(name, "Accept-Ranges"))       return field::accept_ranges;
    if (string::iequals(name, "Age"))                 return field::age;
    if (string::iequals(name, "ETag"))                return field::etag;
    if (string::iequals(name, "Location"))            return field::location;
    if (string::iequals(name, "Proxy-Authenticate"))  return field::proxy_authenticate;
    if (string::iequals(name, "Retry-After"))         return field::retry_after;
    if (string::iequals(name, "Server"))              return field::server;
    if (string::iequals(name, "Set-Cookie"))          return field::set_cookie;
    if (string::iequals(name, "Vary"))                return field::vary;
    if (string::iequals(name, "WWW-Authenticate"))    return field::www_authenticate;

    // Entity headers
    if (string::iequals(name, "Allow"))               return field::allow;
    if (string::iequals(name, "Content-Disposition")) return field::content_disposition;
    if (string::iequals(name, "Content-Encoding"))    return field::content_encoding;
    if (string::iequals(name, "Content-Language"))    return field::content_language;
    if (string::iequals(name, "Content-Location"))    return field::content_location;
    if (string::iequals(name, "Content-Range"))       return field::content_range;
    if (string::iequals(name, "Expires"))             return field::expires;
    if (string::iequals(name, "Last-Modified"))       return field::last_modified;

    // Custom/Extension headers
    if (string::iequals(name, "X-Forwarded-For"))     return field::x_forwarded_for;
    if (string::iequals(name, "X-Forwarded-Proto"))   return field::x_forwarded_proto;
    if (string::iequals(name, "X-Real-IP"))           return field::x_real_ip;
    if (string::iequals(name, "X-Request-ID"))        return field::x_request_id;

    return field::unknown;
}

} // namespace http
} // namespace mini_http

/**
 * @file status.cpp
 * @brief HTTP status code implementation
 */

#include "mini_http/http/status.hpp"

namespace mini_http {
namespace http {

status int_to_status(int code) noexcept {
    switch (code) {
        case 100: return status::continue_;
        case 101: return status::switching_protocols;
        case 102: return status::processing;
        case 200: return status::ok;
        case 201: return status::created;
        case 202: return status::accepted;
        case 203: return status::non_authoritative_information;
        case 204: return status::no_content;
        case 205: return status::reset_content;
        case 206: return status::partial_content;
        case 207: return status::multi_status;
        case 208: return status::already_reported;
        case 226: return status::im_used;
        case 300: return status::multiple_choices;
        case 301: return status::moved_permanently;
        case 302: return status::found;
        case 303: return status::see_other;
        case 304: return status::not_modified;
        case 305: return status::use_proxy;
        case 307: return status::temporary_redirect;
        case 308: return status::permanent_redirect;
        case 400: return status::bad_request;
        case 401: return status::unauthorized;
        case 402: return status::payment_required;
        case 403: return status::forbidden;
        case 404: return status::not_found;
        case 405: return status::method_not_allowed;
        case 406: return status::not_acceptable;
        case 407: return status::proxy_authentication_required;
        case 408: return status::request_timeout;
        case 409: return status::conflict;
        case 410: return status::gone;
        case 411: return status::length_required;
        case 412: return status::precondition_failed;
        case 413: return status::payload_too_large;
        case 414: return status::uri_too_long;
        case 415: return status::unsupported_media_type;
        case 416: return status::range_not_satisfiable;
        case 417: return status::expectation_failed;
        case 418: return status::im_a_teapot;
        case 421: return status::misdirected_request;
        case 422: return status::unprocessable_entity;
        case 423: return status::locked;
        case 424: return status::failed_dependency;
        case 425: return status::too_early;
        case 426: return status::upgrade_required;
        case 428: return status::precondition_required;
        case 429: return status::too_many_requests;
        case 431: return status::request_header_fields_too_large;
        case 451: return status::unavailable_for_legal_reasons;
        case 500: return status::internal_server_error;
        case 501: return status::not_implemented;
        case 502: return status::bad_gateway;
        case 503: return status::service_unavailable;
        case 504: return status::gateway_timeout;
        case 505: return status::http_version_not_supported;
        case 506: return status::variant_also_negotiates;
        case 507: return status::insufficient_storage;
        case 508: return status::loop_detected;
        case 510: return status::not_extended;
        case 511: return status::network_authentication_required;
        default:  return static_cast<status>(code);
    }
}

std::string_view reason_phrase(status s) noexcept {
    return reason_phrase(static_cast<int>(s));
}

std::string_view reason_phrase(int code) noexcept {
    switch (code) {
        // 1xx Informational
        case 100: return "Continue";
        case 101: return "Switching Protocols";
        case 102: return "Processing";

        // 2xx Success
        case 200: return "OK";
        case 201: return "Created";
        case 202: return "Accepted";
        case 203: return "Non-Authoritative Information";
        case 204: return "No Content";
        case 205: return "Reset Content";
        case 206: return "Partial Content";
        case 207: return "Multi-Status";
        case 208: return "Already Reported";
        case 226: return "IM Used";

        // 3xx Redirection
        case 300: return "Multiple Choices";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 303: return "See Other";
        case 304: return "Not Modified";
        case 305: return "Use Proxy";
        case 307: return "Temporary Redirect";
        case 308: return "Permanent Redirect";

        // 4xx Client Error
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 402: return "Payment Required";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 406: return "Not Acceptable";
        case 407: return "Proxy Authentication Required";
        case 408: return "Request Timeout";
        case 409: return "Conflict";
        case 410: return "Gone";
        case 411: return "Length Required";
        case 412: return "Precondition Failed";
        case 413: return "Payload Too Large";
        case 414: return "URI Too Long";
        case 415: return "Unsupported Media Type";
        case 416: return "Range Not Satisfiable";
        case 417: return "Expectation Failed";
        case 418: return "I'm a teapot";
        case 421: return "Misdirected Request";
        case 422: return "Unprocessable Entity";
        case 423: return "Locked";
        case 424: return "Failed Dependency";
        case 425: return "Too Early";
        case 426: return "Upgrade Required";
        case 428: return "Precondition Required";
        case 429: return "Too Many Requests";
        case 431: return "Request Header Fields Too Large";
        case 451: return "Unavailable For Legal Reasons";

        // 5xx Server Error
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 502: return "Bad Gateway";
        case 503: return "Service Unavailable";
        case 504: return "Gateway Timeout";
        case 505: return "HTTP Version Not Supported";
        case 506: return "Variant Also Negotiates";
        case 507: return "Insufficient Storage";
        case 508: return "Loop Detected";
        case 510: return "Not Extended";
        case 511: return "Network Authentication Required";

        default: return "Unknown";
    }
}

} // namespace http
} // namespace mini_http

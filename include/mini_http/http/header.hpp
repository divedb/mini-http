/**
 * @file header.hpp
 * @brief HTTP request and response header structures
 *
 * This file defines the header structures for HTTP requests and responses.
 */

#ifndef MINI_HTTP_HTTP_HEADER_HPP
#define MINI_HTTP_HTTP_HEADER_HPP

#include "fields.hpp"
#include "method.hpp"
#include "status.hpp"
#include "version.hpp"

#include <string>

namespace mini_http {
namespace http {

/**
 * @brief HTTP request header
 *
 * Contains the request line (method, target, version) and headers.
 */
class request_header {
public:
    /// Default constructor
    request_header() = default;

    /// Construct with method, target, and optional version
    explicit request_header(method m, std::string target, version v = version::http_1_0)
        : method_(m), target_(std::move(target)), version_(v) {}

    // =========================================================================
    // Accessors
    // =========================================================================

    /// Get the HTTP method
    [[nodiscard]] method method() const noexcept { return method_; }

    /// Set the HTTP method
    void method(http::method m) noexcept { method_ = m; }

    /// Get the request target (URI path)
    [[nodiscard]] std::string_view target() const noexcept { return target_; }

    /// Set the request target
    void target(std::string t) { target_ = std::move(t); }

    /// Get the HTTP version
    [[nodiscard]] version version() const noexcept { return version_; }

    /// Set the HTTP version
    void version(http::version v) noexcept { version_ = v; }

    /// Get the headers (mutable)
    [[nodiscard]] fields& fields() noexcept { return fields_; }

    /// Get the headers (const)
    [[nodiscard]] const http::fields& fields() const noexcept { return fields_; }

    // =========================================================================
    // Convenience methods
    // =========================================================================

    /// Get Host header value
    [[nodiscard]] std::string_view host() const noexcept {
        return fields_.host();
    }

    /// Set Host header
    void host(std::string_view h) {
        fields_.host(h);
    }

    /// Get Content-Length
    [[nodiscard]] std::size_t content_length() const noexcept {
        return fields_.content_length();
    }

    /// Set Content-Length
    void content_length(std::size_t len) {
        fields_.content_length(len);
    }

    /// Get Content-Type
    [[nodiscard]] std::string_view content_type() const noexcept {
        return fields_.content_type();
    }

    /// Set Content-Type
    void content_type(std::string_view type) {
        fields_.content_type(type);
    }

    /// Check if keep-alive is requested
    [[nodiscard]] bool keep_alive() const noexcept {
        return fields_.keep_alive();
    }

    /// Set keep-alive
    void keep_alive(bool keep) {
        fields_.keep_alive(keep);
    }

    /// Clear all fields
    void clear() {
        target_.clear();
        fields_.clear();
    }

private:
    http::method method_ = method::get;
    std::string target_;
    http::version version_ = version::http_1_0;
    http::fields fields_;
};

/**
 * @brief HTTP response header
 *
 * Contains the status line (version, status, reason) and headers.
 */
class response_header {
public:
    /// Default constructor (200 OK)
    response_header() = default;

    /// Construct with status code
    explicit response_header(status s, version v = version::http_1_0)
        : status_(s), version_(v) {}

    /// Construct with status code and reason phrase
    response_header(status s, std::string reason, version v = version::http_1_0)
        : status_(s), reason_(std::move(reason)), version_(v) {}

    // =========================================================================
    // Accessors
    // =========================================================================

    /// Get the HTTP version
    [[nodiscard]] version version() const noexcept { return version_; }

    /// Set the HTTP version
    void version(http::version v) noexcept { version_ = v; }

    /// Get the status code
    [[nodiscard]] status status() const noexcept { return status_; }

    /// Set the status code
    void status(http::status s) noexcept { status_ = s; }

    /// Get the reason phrase
    [[nodiscard]] std::string_view reason() const noexcept {
        if (!reason_.empty()) {
            return reason_;
        }
        return reason_phrase(status_);
    }

    /// Set a custom reason phrase
    void reason(std::string r) { reason_ = std::move(r); }

    /// Get the headers (mutable)
    [[nodiscard]] fields& fields() noexcept { return fields_; }

    /// Get the headers (const)
    [[nodiscard]] const http::fields& fields() const noexcept { return fields_; }

    // =========================================================================
    // Convenience methods
    // =========================================================================

    /// Get Content-Length
    [[nodiscard]] std::size_t content_length() const noexcept {
        return fields_.content_length();
    }

    /// Set Content-Length
    void content_length(std::size_t len) {
        fields_.content_length(len);
    }

    /// Get Content-Type
    [[nodiscard]] std::string_view content_type() const noexcept {
        return fields_.content_type();
    }

    /// Set Content-Type
    void content_type(std::string_view type) {
        fields_.content_type(type);
    }

    /// Get Server header
    [[nodiscard]] std::string_view server() const noexcept {
        return fields_[field::server];
    }

    /// Set Server header
    void server(std::string_view s) {
        fields_.set(field::server, s);
    }

    /// Get Location header (for redirects)
    [[nodiscard]] std::string_view location() const noexcept {
        return fields_[field::location];
    }

    /// Set Location header (for redirects)
    void location(std::string_view loc) {
        fields_.set(field::location, loc);
    }

    /// Check if keep-alive is enabled
    [[nodiscard]] bool keep_alive() const noexcept {
        return fields_.keep_alive();
    }

    /// Set keep-alive
    void keep_alive(bool keep) {
        fields_.keep_alive(keep);
    }

    /// Clear all fields
    void clear() {
        reason_.clear();
        fields_.clear();
    }

private:
    http::status status_ = status::ok;
    std::string reason_;
    http::version version_ = version::http_1_0;
    http::fields fields_;
};

// ============================================================================
// Factory functions for common responses
// ============================================================================

/**
 * @brief Create a 200 OK response header
 */
[[nodiscard]] inline response_header ok_response() {
    return response_header(status::ok);
}

/**
 * @brief Create a 201 Created response header
 */
[[nodiscard]] inline response_header created_response() {
    return response_header(status::created);
}

/**
 * @brief Create a 204 No Content response header
 */
[[nodiscard]] inline response_header no_content_response() {
    return response_header(status::no_content);
}

/**
 * @brief Create a 301 Moved Permanently response header
 */
[[nodiscard]] inline response_header moved_permanently_response(std::string_view location) {
    response_header resp(status::moved_permanently);
    resp.location(location);
    return resp;
}

/**
 * @brief Create a 302 Found response header
 */
[[nodiscard]] inline response_header found_response(std::string_view location) {
    response_header resp(status::found);
    resp.location(location);
    return resp;
}

/**
 * @brief Create a 304 Not Modified response header
 */
[[nodiscard]] inline response_header not_modified_response() {
    return response_header(status::not_modified);
}

/**
 * @brief Create a 400 Bad Request response header
 */
[[nodiscard]] inline response_header bad_request_response() {
    return response_header(status::bad_request);
}

/**
 * @brief Create a 401 Unauthorized response header
 */
[[nodiscard]] inline response_header unauthorized_response() {
    return response_header(status::unauthorized);
}

/**
 * @brief Create a 403 Forbidden response header
 */
[[nodiscard]] inline response_header forbidden_response() {
    return response_header(status::forbidden);
}

/**
 * @brief Create a 404 Not Found response header
 */
[[nodiscard]] inline response_header not_found_response() {
    return response_header(status::not_found);
}

/**
 * @brief Create a 405 Method Not Allowed response header
 */
[[nodiscard]] inline response_header method_not_allowed_response() {
    return response_header(status::method_not_allowed);
}

/**
 * @brief Create a 413 Payload Too Large response header
 */
[[nodiscard]] inline response_header payload_too_large_response() {
    return response_header(status::payload_too_large);
}

/**
 * @brief Create a 500 Internal Server Error response header
 */
[[nodiscard]] inline response_header internal_server_error_response() {
    return response_header(status::internal_server_error);
}

/**
 * @brief Create a 501 Not Implemented response header
 */
[[nodiscard]] inline response_header not_implemented_response() {
    return response_header(status::not_implemented);
}

/**
 * @brief Create a 503 Service Unavailable response header
 */
[[nodiscard]] inline response_header service_unavailable_response() {
    return response_header(status::service_unavailable);
}

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_HEADER_HPP

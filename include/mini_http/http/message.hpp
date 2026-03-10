/**
 * @file message.hpp
 * @brief HTTP message structures
 *
 * This file defines complete HTTP request and response messages,
 * combining headers and body.
 */

#ifndef MINI_HTTP_HTTP_MESSAGE_HPP
#define MINI_HTTP_HTTP_MESSAGE_HPP

#include "header.hpp"

#include <span>
#include <string>
#include <vector>

namespace mini_http {
namespace http {

// Forward declarations
class request;
class response;

// ============================================================================
// Body types
// ============================================================================

/**
 * @brief Simple string-based body
 *
 * For simplicity, we use a vector<char> for body storage.
 * This can be replaced with a more sophisticated body type later.
 */
using body_type = std::vector<char>;

/**
 * @brief Create a body from a string
 */
[[nodiscard]] inline body_type make_body(std::string_view s) {
    return body_type(s.begin(), s.end());
}

/**
 * @brief Create a body from a span
 */
[[nodiscard]] inline body_type make_body(std::span<const char> data) {
    return body_type(data.begin(), data.end());
}

/**
 * @brief Get body as string view
 */
[[nodiscard]] inline std::string_view body_to_string(const body_type& body) {
    return std::string_view(body.data(), body.size());
}

// ============================================================================
// Request
// ============================================================================

/**
 * @brief HTTP request message
 *
 * Contains request header and optional body.
 */
class request {
public:
    /// Default constructor
    request() = default;

    /// Construct with header
    explicit request(request_header hdr) : header_(std::move(hdr)) {}

    /// Construct with method and target
    request(method m, std::string target, version v = version::http_1_0)
        : header_(m, std::move(target), v) {}

    // =========================================================================
    // Header access
    // =========================================================================

    /// Get the request header (mutable)
    [[nodiscard]] request_header& header() noexcept { return header_; }

    /// Get the request header (const)
    [[nodiscard]] const request_header& header() const noexcept { return header_; }

    /// Get the method
    [[nodiscard]] http::method method() const noexcept { return header_.method(); }

    /// Set the method
    void method(http::method m) noexcept { header_.method(m); }

    /// Get the target
    [[nodiscard]] std::string_view target() const noexcept { return header_.target(); }

    /// Set the target
    void target(std::string t) { header_.target(std::move(t)); }

    /// Get the version
    [[nodiscard]] http::version version() const noexcept { return header_.version(); }

    /// Set the version
    void version(http::version v) noexcept { header_.version(v); }

    /// Get the fields
    [[nodiscard]] http::fields& fields() noexcept { return header_.fields(); }

    /// Get the fields (const)
    [[nodiscard]] const http::fields& fields() const noexcept { return header_.fields(); }

    // =========================================================================
    // Body access
    // =========================================================================

    /// Get the body (mutable)
    [[nodiscard]] body_type& body() noexcept { return body_; }

    /// Get the body (const)
    [[nodiscard]] const body_type& body() const noexcept { return body_; }

    /// Get body as string view
    [[nodiscard]] std::string_view body_string() const noexcept {
        return body_to_string(body_);
    }

    /// Get body as span
    [[nodiscard]] std::span<const char> body_span() const noexcept {
        return body_;
    }

    /// Set the body (copy)
    void body(std::span<const char> data) {
        body_.assign(data.begin(), data.end());
        update_content_length();
    }

    /// Set the body (string)
    void body(std::string_view s) {
        body_ = make_body(s);
        update_content_length();
    }

    /// Set the body (move)
    void body(body_type&& b) {
        body_ = std::move(b);
        update_content_length();
    }

    /// Check if body is empty
    [[nodiscard]] bool has_body() const noexcept {
        return !body_.empty();
    }

    /// Get body size
    [[nodiscard]] std::size_t body_size() const noexcept {
        return body_.size();
    }

    // =========================================================================
    // Convenience methods
    // =========================================================================

    /// Get Host header
    [[nodiscard]] std::string_view host() const noexcept {
        return header_.host();
    }

    /// Set Host header
    void host(std::string_view h) {
        header_.host(h);
    }

    /// Get Content-Type
    [[nodiscard]] std::string_view content_type() const noexcept {
        return header_.content_type();
    }

    /// Set Content-Type
    void content_type(std::string_view type) {
        header_.content_type(type);
    }

    /// Get Content-Length from header
    [[nodiscard]] std::size_t content_length() const noexcept {
        return header_.content_length();
    }

    /// Clear the request
    void clear() {
        header_.clear();
        body_.clear();
    }

private:
    void update_content_length() {
        header_.content_length(body_.size());
    }

    request_header header_;
    body_type body_;
};

// ============================================================================
// Response
// ============================================================================

/**
 * @brief HTTP response message
 *
 * Contains response header and optional body.
 */
class response {
public:
    /// Default constructor (200 OK)
    response() = default;

    /// Construct with header
    explicit response(response_header hdr) : header_(std::move(hdr)) {}

    /// Construct with status
    explicit response(http::status s, version v = version::http_1_0)
        : header_(s, v) {}

    /// Construct with status and reason
    response(http::status s, std::string reason, version v = version::http_1_0)
        : header_(s, std::move(reason), v) {}

    // =========================================================================
    // Header access
    // =========================================================================

    /// Get the response header (mutable)
    [[nodiscard]] response_header& header() noexcept { return header_; }

    /// Get the response header (const)
    [[nodiscard]] const response_header& header() const noexcept { return header_; }

    /// Get the status
    [[nodiscard]] http::status status() const noexcept { return header_.status(); }

    /// Set the status
    void status(http::status s) noexcept { header_.status(s); }

    /// Get the version
    [[nodiscard]] http::version version() const noexcept { return header_.version(); }

    /// Set the version
    void version(http::version v) noexcept { header_.version(v); }

    /// Get the reason phrase
    [[nodiscard]] std::string_view reason() const noexcept { return header_.reason(); }

    /// Set a custom reason phrase
    void reason(std::string r) { header_.reason(std::move(r)); }

    /// Get the fields
    [[nodiscard]] http::fields& fields() noexcept { return header_.fields(); }

    /// Get the fields (const)
    [[nodiscard]] const http::fields& fields() const noexcept { return header_.fields(); }

    // =========================================================================
    // Body access
    // =========================================================================

    /// Get the body (mutable)
    [[nodiscard]] body_type& body() noexcept { return body_; }

    /// Get the body (const)
    [[nodiscard]] const body_type& body() const noexcept { return body_; }

    /// Get body as string view
    [[nodiscard]] std::string_view body_string() const noexcept {
        return body_to_string(body_);
    }

    /// Get body as span
    [[nodiscard]] std::span<const char> body_span() const noexcept {
        return body_;
    }

    /// Set the body (copy)
    void body(std::span<const char> data) {
        body_.assign(data.begin(), data.end());
        update_content_length();
    }

    /// Set the body (string)
    void body(std::string_view s) {
        body_ = make_body(s);
        update_content_length();
    }

    /// Set the body (move)
    void body(body_type&& b) {
        body_ = std::move(b);
        update_content_length();
    }

    /// Check if body is empty
    [[nodiscard]] bool has_body() const noexcept {
        return !body_.empty();
    }

    /// Get body size
    [[nodiscard]] std::size_t body_size() const noexcept {
        return body_.size();
    }

    // =========================================================================
    // Convenience methods
    // =========================================================================

    /// Get Content-Type
    [[nodiscard]] std::string_view content_type() const noexcept {
        return header_.content_type();
    }

    /// Set Content-Type
    void content_type(std::string_view type) {
        header_.content_type(type);
    }

    /// Get Content-Length from header
    [[nodiscard]] std::size_t content_length() const noexcept {
        return header_.content_length();
    }

    /// Set Server header
    void server(std::string_view s) {
        header_.server(s);
    }

    /// Set Location header (for redirects)
    void location(std::string_view loc) {
        header_.location(loc);
    }

    /// Check if keep-alive is enabled
    [[nodiscard]] bool keep_alive() const noexcept {
        return header_.keep_alive();
    }

    /// Set keep-alive
    void keep_alive(bool keep) {
        header_.keep_alive(keep);
    }

    /// Clear the response
    void clear() {
        header_.clear();
        body_.clear();
    }

    // =========================================================================
    // Factory methods for common responses
    // =========================================================================

    /**
     * @brief Create a simple text response
     */
    [[nodiscard]] static response text(std::string_view content,
                                        http::status s = status::ok) {
        response resp(s);
        resp.content_type("text/plain; charset=utf-8");
        resp.body(content);
        return resp;
    }

    /**
     * @brief Create an HTML response
     */
    [[nodiscard]] static response html(std::string_view content,
                                        http::status s = status::ok) {
        response resp(s);
        resp.content_type("text/html; charset=utf-8");
        resp.body(content);
        return resp;
    }

    /**
     * @brief Create a JSON response
     */
    [[nodiscard]] static response json(std::string_view content,
                                        http::status s = status::ok) {
        response resp(s);
        resp.content_type("application/json; charset=utf-8");
        resp.body(content);
        return resp;
    }

    /**
     * @brief Create a redirect response
     */
    [[nodiscard]] static response redirect(std::string_view location,
                                            http::status s = status::found) {
        response resp(s);
        resp.location(location);
        return resp;
    }

private:
    void update_content_length() {
        header_.content_length(body_.size());
    }

    response_header header_;
    body_type body_;
};

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_MESSAGE_HPP

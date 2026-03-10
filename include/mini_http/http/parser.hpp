/**
 * @file parser.hpp
 * @brief HTTP message parser
 *
 * This file provides incremental HTTP message parsers using a state machine.
 */

#ifndef MINI_HTTP_HTTP_PARSER_HPP
#define MINI_HTTP_HTTP_PARSER_HPP

#include "header.hpp"
#include "message.hpp"

#include "../core/error.hpp"
#include "../core/result.hpp"

#include <cstddef>
#include <string>
#include <string_view>

namespace mini_http {
namespace http {

// ============================================================================
// Parser configuration
// ============================================================================

/**
 * @brief Parser configuration options
 */
struct parser_options {
    /// Maximum allowed size for HTTP start line (default: 8KB)
    std::size_t max_start_line_size = 8192;

    /// Maximum allowed size for header section (default: 64KB)
    std::size_t max_header_size = 65536;

    /// Maximum allowed size for message body (default: 10MB)
    std::size_t max_body_size = 10485760;

    /// Maximum number of headers allowed (default: 100)
    std::size_t max_header_count = 100;
};

// ============================================================================
// Parser state
// ============================================================================

/**
 * @brief Parser state enumeration
 */
enum class parser_state {
    /// Parsing start line
    start_line,

    /// Parsing header name
    header_name,

    /// Parsing header value
    header_value,

    /// Checking for empty line (end of headers)
    header_end_check,

    /// Parsing message body
    body,

    /// Parsing complete
    complete,

    /// Parse error occurred
    error
};

// ============================================================================
// Request parser
// ============================================================================

/**
 * @brief Incremental HTTP request parser
 */
class request_parser {
public:
    explicit request_parser(const parser_options& opts = parser_options{});
    ~request_parser() = default;

    request_parser(const request_parser&) = delete;
    request_parser& operator=(const request_parser&) = delete;
    request_parser(request_parser&&) noexcept = default;
    request_parser& operator=(request_parser&&) noexcept = default;

    /**
     * @brief Consume input data
     */
    [[nodiscard]] Result<std::size_t> consume(std::string_view data);

    /**
     * @brief Check if parsing is complete
     */
    [[nodiscard]] bool is_complete() const noexcept {
        return state_ == parser_state::complete;
    }

    /**
     * @brief Check if an error occurred
     */
    [[nodiscard]] bool is_error() const noexcept {
        return state_ == parser_state::error;
    }

    /**
     * @brief Get the current parser state
     */
    [[nodiscard]] parser_state state() const noexcept {
        return state_;
    }

    /**
     * @brief Get the error code if parsing failed
     */
    [[nodiscard]] std::error_code error() const noexcept {
        return error_;
    }

    /**
     * @brief Release the parsed request
     */
    [[nodiscard]] Result<request> release();

    /**
     * @brief Get a const reference to the partial request
     */
    [[nodiscard]] const request& partial() const noexcept {
        return request_;
    }

    /**
     * @brief Reset the parser
     */
    void reset();

    [[nodiscard]] const parser_options& options() const noexcept {
        return options_;
    }

    [[nodiscard]] std::size_t bytes_consumed() const noexcept {
        return total_consumed_;
    }

private:
    Result<std::size_t> parse_step(std::string_view data);
    Result<std::size_t> parse_start_line(std::string_view data);
    Result<std::size_t> parse_header_name(std::string_view data);
    Result<std::size_t> parse_header_value(std::string_view data);
    Result<std::size_t> parse_header_end_check(std::string_view data);
    Result<std::size_t> parse_body(std::string_view data);
    void finish_headers();

    parser_options options_;
    parser_state state_ = parser_state::start_line;
    std::error_code error_;

    request request_;
    std::string buffer_;

    std::size_t total_consumed_ = 0;
    std::size_t header_bytes_ = 0;
    std::size_t body_bytes_needed_ = 0;
    std::size_t body_bytes_read_ = 0;
    std::size_t header_count_ = 0;

    std::string current_header_name_;
};

// ============================================================================
// Response parser
// ============================================================================

/**
 * @brief Incremental HTTP response parser
 */
class response_parser {
public:
    explicit response_parser(const parser_options& opts = parser_options{});
    ~response_parser() = default;

    response_parser(const response_parser&) = delete;
    response_parser& operator=(const response_parser&) = delete;
    response_parser(response_parser&&) noexcept = default;
    response_parser& operator=(response_parser&&) noexcept = default;

    [[nodiscard]] Result<std::size_t> consume(std::string_view data);

    [[nodiscard]] bool is_complete() const noexcept {
        return state_ == parser_state::complete;
    }

    [[nodiscard]] bool is_error() const noexcept {
        return state_ == parser_state::error;
    }

    [[nodiscard]] parser_state state() const noexcept {
        return state_;
    }

    [[nodiscard]] std::error_code error() const noexcept {
        return error_;
    }

    [[nodiscard]] Result<response> release();

    [[nodiscard]] const response& partial() const noexcept {
        return response_;
    }

    void reset();

    [[nodiscard]] const parser_options& options() const noexcept {
        return options_;
    }

    [[nodiscard]] std::size_t bytes_consumed() const noexcept {
        return total_consumed_;
    }

private:
    Result<std::size_t> parse_step(std::string_view data);
    Result<std::size_t> parse_start_line(std::string_view data);
    Result<std::size_t> parse_header_name(std::string_view data);
    Result<std::size_t> parse_header_value(std::string_view data);
    Result<std::size_t> parse_header_end_check(std::string_view data);
    Result<std::size_t> parse_body(std::string_view data);
    void finish_headers();

    parser_options options_;
    parser_state state_ = parser_state::start_line;
    std::error_code error_;

    response response_;
    std::string buffer_;

    std::size_t total_consumed_ = 0;
    std::size_t header_bytes_ = 0;
    std::size_t body_bytes_needed_ = 0;
    std::size_t body_bytes_read_ = 0;
    std::size_t header_count_ = 0;

    std::string current_header_name_;
};

// ============================================================================
// Utility functions
// ============================================================================

/**
 * @brief Parse a complete request from a string
 */
[[nodiscard]] Result<request> parse_request(std::string_view data);

/**
 * @brief Parse a complete response from a string
 */
[[nodiscard]] Result<response> parse_response(std::string_view data);

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_PARSER_HPP

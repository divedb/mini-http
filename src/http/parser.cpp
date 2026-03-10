/**
 * @file parser.cpp
 * @brief HTTP message parser implementation
 */

#include "mini_http/http/parser.hpp"

#include "mini_http/core/string.hpp"

#include <algorithm>
#include <charconv>
#include <cstring>

namespace mini_http {
namespace http {

// ============================================================================
// Helper functions
// ============================================================================

namespace {

/**
 * @brief Find CRLF in a string view
 */
[[nodiscard]] std::size_t find_crlf(std::string_view data) noexcept {
    for (std::size_t i = 0; i + 1 < data.size(); ++i) {
        if (data[i] == '\r' && data[i + 1] == '\n') {
            return i;
        }
    }
    return std::string_view::npos;
}

/**
 * @brief Parse Content-Length value
 */
[[nodiscard]] std::size_t parse_content_length(std::string_view value) noexcept {
    if (value.empty()) return 0;

    auto trimmed = string::trim(value);
    if (trimmed.empty()) return 0;

    std::size_t result = 0;
    auto [ptr, ec] = std::from_chars(trimmed.data(), trimmed.data() + trimmed.size(), result);

    if (ec == std::errc{} && ptr == trimmed.data() + trimmed.size()) {
        return result;
    }
    return 0;
}

} // anonymous namespace

// ============================================================================
// request_parser implementation
// ============================================================================

request_parser::request_parser(const parser_options& opts)
    : options_(opts) {
    buffer_.reserve(8192);
}

void request_parser::reset() {
    state_ = parser_state::start_line;
    error_.clear();
    request_ = request{};
    buffer_.clear();
    total_consumed_ = 0;
    header_bytes_ = 0;
    body_bytes_needed_ = 0;
    body_bytes_read_ = 0;
    header_count_ = 0;
    current_header_name_.clear();
}

Result<std::size_t> request_parser::consume(std::string_view data) {
    if (data.empty()) {
        return std::size_t{0};
    }

    buffer_.append(data);
    std::size_t consumed_this_call = 0;

    while (state_ != parser_state::complete && state_ != parser_state::error) {
        Result<std::size_t> result = parse_step(buffer_);

        if (!result) {
            error_ = result.error();
            state_ = parser_state::error;
            break;
        }

        if (*result == 0) {
            // Need more data
            break;
        }

        consumed_this_call += *result;
        buffer_.erase(0, *result);
    }

    total_consumed_ += consumed_this_call;
    return consumed_this_call;
}

Result<std::size_t> request_parser::parse_step(std::string_view data) {
    switch (state_) {
        case parser_state::start_line:
            return parse_start_line(data);
        case parser_state::header_name:
            return parse_header_name(data);
        case parser_state::header_value:
            return parse_header_value(data);
        case parser_state::header_end_check:
            return parse_header_end_check(data);
        case parser_state::body:
            return parse_body(data);
        case parser_state::complete:
        case parser_state::error:
            return std::size_t{0};
    }
    return std::size_t{0};
}

Result<std::size_t> request_parser::parse_start_line(std::string_view data) {
    auto crlf_pos = find_crlf(data);
    if (crlf_pos == std::string_view::npos) {
        if (data.size() > options_.max_start_line_size) {
            return fail<std::size_t>(error::code::request_line_too_long);
        }
        return std::size_t{0};
    }

    if (crlf_pos > options_.max_start_line_size) {
        return fail<std::size_t>(error::code::request_line_too_long);
    }

    auto start_line = data.substr(0, crlf_pos);

    // Parse: METHOD TARGET HTTP/VERSION
    auto sp1 = start_line.find(' ');
    if (sp1 == std::string_view::npos) {
        return fail<std::size_t>(error::code::bad_method);
    }

    auto sp2 = start_line.find(' ', sp1 + 1);
    if (sp2 == std::string_view::npos) {
        return fail<std::size_t>(error::code::bad_target);
    }

    auto method_str = start_line.substr(0, sp1);
    auto target_str = start_line.substr(sp1 + 1, sp2 - sp1 - 1);
    auto version_str = start_line.substr(sp2 + 1);

    // Parse method
    auto m = parse_method(method_str);
    if (!m) {
        return fail<std::size_t>(error::code::bad_method);
    }
    request_.header().method(*m);
    request_.header().target(std::string(target_str));

    // Parse version
    auto v = parse_version(version_str);
    request_.header().version(v);

    state_ = parser_state::header_name;
    header_bytes_ = crlf_pos + 2;

    return crlf_pos + 2;
}

Result<std::size_t> request_parser::parse_header_name(std::string_view data) {
    // Check for empty line first (end of headers)
    auto crlf_pos = find_crlf(data);
    if (crlf_pos == 0) {
        // No more headers - finish and consume the CRLF
        finish_headers();
        header_bytes_ += 2;

        if (body_bytes_needed_ > 0) {
            state_ = parser_state::body;
        } else {
            state_ = parser_state::complete;
        }
        return std::size_t{2};
    }

    auto colon_pos = data.find(':');
    if (colon_pos == std::string_view::npos) {
        if (data.size() > 1024) {
            return fail<std::size_t>(error::code::bad_header_name);
        }
        return std::size_t{0};
    }

    auto name = data.substr(0, colon_pos);
    if (!string::is_token(string::trim(name))) {
        return fail<std::size_t>(error::code::bad_header_name);
    }

    current_header_name_ = std::string(string::trim(name));
    state_ = parser_state::header_value;
    header_bytes_ += colon_pos + 1;

    return colon_pos + 1;
}

Result<std::size_t> request_parser::parse_header_value(std::string_view data) {
    auto crlf_pos = find_crlf(data);
    if (crlf_pos == std::string_view::npos) {
        if (data.size() > 8192) {
            return fail<std::size_t>(error::code::bad_header_value);
        }
        return std::size_t{0};
    }

    auto value = data.substr(0, crlf_pos);
    auto trimmed_value = string::trim(value);

    request_.header().fields().append(current_header_name_, trimmed_value);
    header_count_++;

    if (header_count_ > options_.max_header_count) {
        return fail<std::size_t>(error::code::too_many_headers);
    }

    header_bytes_ += crlf_pos + 2;
    if (header_bytes_ > options_.max_header_size) {
        return fail<std::size_t>(error::code::header_too_large);
    }

    state_ = parser_state::header_name;
    current_header_name_.clear();

    return crlf_pos + 2;
}

Result<std::size_t> request_parser::parse_header_end_check(std::string_view data) {
    auto crlf_pos = find_crlf(data);
    if (crlf_pos == std::string_view::npos) {
        return std::size_t{0};
    }

    if (crlf_pos == 0) {
        // Empty line - headers complete
        finish_headers();
        header_bytes_ += 2;

        if (body_bytes_needed_ > 0) {
            state_ = parser_state::body;
        } else {
            state_ = parser_state::complete;
        }
        return std::size_t{2};
    }

    // More headers to come - transition without consuming bytes
    // The next iteration will parse the header name
    state_ = parser_state::header_name;
    // Don't return 0 - instead continue to parse the header name directly
    // by not advancing the buffer
    return std::size_t{0};  // This will cause loop to break, but state changed
}

Result<std::size_t> request_parser::parse_body(std::string_view data) {
    if (body_bytes_needed_ == 0) {
        state_ = parser_state::complete;
        return std::size_t{0};
    }

    auto bytes_to_read = std::min(data.size(), body_bytes_needed_ - body_bytes_read_);

    if (bytes_to_read > 0) {
        auto& body = request_.body();
        body.insert(body.end(), data.begin(), data.begin() + bytes_to_read);
        body_bytes_read_ += bytes_to_read;
    }

    if (body_bytes_read_ >= body_bytes_needed_) {
        state_ = parser_state::complete;
    }

    return bytes_to_read;
}

void request_parser::finish_headers() {
    auto content_length_str = request_.header().fields().get(field::content_length);
    if (content_length_str) {
        body_bytes_needed_ = parse_content_length(*content_length_str);
        if (body_bytes_needed_ > options_.max_body_size) {
            error_ = make_error_code(error::code::body_too_large);
            state_ = parser_state::error;
            return;
        }
    } else {
        body_bytes_needed_ = 0;
    }
}

Result<request> request_parser::release() {
    if (!is_complete()) {
        if (is_error()) {
            return fail<request>(static_cast<error::code>(error_.value()));
        }
        return fail<request>(error::code::unexpected_eof);
    }

    auto req = std::move(request_);
    reset();
    return req;
}

// ============================================================================
// response_parser implementation
// ============================================================================

response_parser::response_parser(const parser_options& opts)
    : options_(opts) {
    buffer_.reserve(8192);
}

void response_parser::reset() {
    state_ = parser_state::start_line;
    error_.clear();
    response_ = response{};
    buffer_.clear();
    total_consumed_ = 0;
    header_bytes_ = 0;
    body_bytes_needed_ = 0;
    body_bytes_read_ = 0;
    header_count_ = 0;
    current_header_name_.clear();
}

Result<std::size_t> response_parser::consume(std::string_view data) {
    if (data.empty()) {
        return std::size_t{0};
    }

    buffer_.append(data);
    std::size_t consumed_this_call = 0;

    while (state_ != parser_state::complete && state_ != parser_state::error) {
        Result<std::size_t> result = parse_step(buffer_);

        if (!result) {
            error_ = result.error();
            state_ = parser_state::error;
            break;
        }

        if (*result == 0) {
            break;
        }

        consumed_this_call += *result;
        buffer_.erase(0, *result);
    }

    total_consumed_ += consumed_this_call;
    return consumed_this_call;
}

Result<std::size_t> response_parser::parse_step(std::string_view data) {
    switch (state_) {
        case parser_state::start_line:
            return parse_start_line(data);
        case parser_state::header_name:
            return parse_header_name(data);
        case parser_state::header_value:
            return parse_header_value(data);
        case parser_state::header_end_check:
            return parse_header_end_check(data);
        case parser_state::body:
            return parse_body(data);
        case parser_state::complete:
        case parser_state::error:
            return std::size_t{0};
    }
    return std::size_t{0};
}

Result<std::size_t> response_parser::parse_start_line(std::string_view data) {
    auto crlf_pos = find_crlf(data);
    if (crlf_pos == std::string_view::npos) {
        if (data.size() > options_.max_start_line_size) {
            return fail<std::size_t>(error::code::request_line_too_long);
        }
        return std::size_t{0};
    }

    if (crlf_pos > options_.max_start_line_size) {
        return fail<std::size_t>(error::code::request_line_too_long);
    }

    auto start_line = data.substr(0, crlf_pos);

    // Parse: HTTP/VERSION STATUS REASON
    auto sp1 = start_line.find(' ');
    if (sp1 == std::string_view::npos) {
        return fail<std::size_t>(error::code::bad_version);
    }

    auto sp2 = start_line.find(' ', sp1 + 1);
    if (sp2 == std::string_view::npos) {
        return fail<std::size_t>(error::code::bad_status);
    }

    auto version_str = start_line.substr(0, sp1);
    auto status_str = start_line.substr(sp1 + 1, sp2 - sp1 - 1);
    auto reason_str = start_line.substr(sp2 + 1);

    auto v = parse_version(version_str);
    response_.header().version(v);

    // Parse status code
    int status_int = 0;
    std::from_chars(status_str.data(), status_str.data() + status_str.size(), status_int);
    response_.header().status(int_to_status(status_int));
    response_.header().reason(std::string(reason_str));

    state_ = parser_state::header_name;
    header_bytes_ = crlf_pos + 2;

    return crlf_pos + 2;
}

Result<std::size_t> response_parser::parse_header_name(std::string_view data) {
    // Check for empty line first (end of headers)
    auto crlf_pos = find_crlf(data);
    if (crlf_pos == 0) {
        // No more headers - finish and consume the CRLF
        finish_headers();
        header_bytes_ += 2;

        if (body_bytes_needed_ > 0) {
            state_ = parser_state::body;
        } else {
            state_ = parser_state::complete;
        }
        return std::size_t{2};
    }

    auto colon_pos = data.find(':');
    if (colon_pos == std::string_view::npos) {
        if (data.size() > 1024) {
            return fail<std::size_t>(error::code::bad_header_name);
        }
        return std::size_t{0};
    }

    auto name = data.substr(0, colon_pos);
    if (!string::is_token(string::trim(name))) {
        return fail<std::size_t>(error::code::bad_header_name);
    }

    current_header_name_ = std::string(string::trim(name));
    state_ = parser_state::header_value;
    header_bytes_ += colon_pos + 1;

    return colon_pos + 1;
}

Result<std::size_t> response_parser::parse_header_value(std::string_view data) {
    auto crlf_pos = find_crlf(data);
    if (crlf_pos == std::string_view::npos) {
        if (data.size() > 8192) {
            return fail<std::size_t>(error::code::bad_header_value);
        }
        return std::size_t{0};
    }

    auto value = data.substr(0, crlf_pos);
    auto trimmed_value = string::trim(value);

    response_.header().fields().append(current_header_name_, trimmed_value);
    header_count_++;

    if (header_count_ > options_.max_header_count) {
        return fail<std::size_t>(error::code::too_many_headers);
    }

    header_bytes_ += crlf_pos + 2;
    if (header_bytes_ > options_.max_header_size) {
        return fail<std::size_t>(error::code::header_too_large);
    }

    state_ = parser_state::header_name;
    current_header_name_.clear();

    return crlf_pos + 2;
}

Result<std::size_t> response_parser::parse_header_end_check(std::string_view data) {
    auto crlf_pos = find_crlf(data);
    if (crlf_pos == std::string_view::npos) {
        return std::size_t{0};
    }

    if (crlf_pos == 0) {
        // Empty line - headers complete
        finish_headers();
        header_bytes_ += 2;

        if (body_bytes_needed_ > 0) {
            state_ = parser_state::body;
        } else {
            state_ = parser_state::complete;
        }
        return std::size_t{2};
    }

    state_ = parser_state::header_name;
    return std::size_t{0};
}

Result<std::size_t> response_parser::parse_body(std::string_view data) {
    if (body_bytes_needed_ == 0) {
        state_ = parser_state::complete;
        return std::size_t{0};
    }

    auto bytes_to_read = std::min(data.size(), body_bytes_needed_ - body_bytes_read_);

    if (bytes_to_read > 0) {
        auto& body = response_.body();
        body.insert(body.end(), data.begin(), data.begin() + bytes_to_read);
        body_bytes_read_ += bytes_to_read;
    }

    if (body_bytes_read_ >= body_bytes_needed_) {
        state_ = parser_state::complete;
    }

    return bytes_to_read;
}

void response_parser::finish_headers() {
    auto content_length_str = response_.header().fields().get(field::content_length);
    if (content_length_str) {
        body_bytes_needed_ = parse_content_length(*content_length_str);
        if (body_bytes_needed_ > options_.max_body_size) {
            error_ = make_error_code(error::code::body_too_large);
            state_ = parser_state::error;
            return;
        }
    } else {
        body_bytes_needed_ = 0;
    }
}

Result<response> response_parser::release() {
    if (!is_complete()) {
        if (is_error()) {
            return fail<response>(static_cast<error::code>(error_.value()));
        }
        return fail<response>(error::code::unexpected_eof);
    }

    auto resp = std::move(response_);
    reset();
    return resp;
}

// ============================================================================
// Utility functions
// ============================================================================

Result<request> parse_request(std::string_view data) {
    request_parser parser;
    auto result = parser.consume(data);
    if (!result) {
        return fail<request>(static_cast<error::code>(result.error().value()));
    }
    return parser.release();
}

Result<response> parse_response(std::string_view data) {
    response_parser parser;
    auto result = parser.consume(data);
    if (!result) {
        return fail<response>(static_cast<error::code>(result.error().value()));
    }
    return parser.release();
}

} // namespace http
} // namespace mini_http

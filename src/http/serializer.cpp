/**
 * @file serializer.cpp
 * @brief HTTP message serializer implementation
 */

#include "mini_http/http/serializer.hpp"

namespace mini_http {
namespace http {

// ============================================================================
// Helper functions
// ============================================================================

namespace {

/**
 * @brief Format header fields to string
 */
void format_headers(const fields& f, std::string& out) {
    for (const auto& field : f) {
        out += field.name;
        out += ": ";
        out += field.value;
        out += "\r\n";
    }
}

} // anonymous namespace

// ============================================================================
// request_serializer implementation
// ============================================================================

request_serializer::request_serializer(const serializer_options& opts)
    : options_(opts) {
    buffer_.reserve(8192);
}

void request_serializer::set(const request& req) {
    reset();
    build_output(req);
}

void request_serializer::build_output(const request& req) {
    buffer_.clear();
    buffer_pos_ = 0;

    // Build start line: METHOD TARGET HTTP/VERSION
    buffer_ += to_string(req.header().method());
    buffer_ += ' ';
    buffer_ += req.header().target();
    buffer_ += ' ';
    buffer_ += to_string(req.header().version());
    buffer_ += "\r\n";

    // Add headers
    format_headers(req.header().fields(), buffer_);

    // End of headers
    buffer_ += "\r\n";

    // Add body if present
    if (!req.body().empty()) {
        buffer_.append(req.body().begin(), req.body().end());
    }

    state_ = state::start_line;  // Ready to output
}

std::string_view request_serializer::next() {
    if (state_ == state::complete) {
        return {};
    }

    if (buffer_pos_ >= buffer_.size()) {
        state_ = state::complete;
        return {};
    }

    return std::string_view(buffer_).substr(buffer_pos_);
}

void request_serializer::consume(std::size_t bytes) {
    if (bytes == 0) return;

    buffer_pos_ += bytes;
    total_written_ += bytes;

    if (buffer_pos_ >= buffer_.size()) {
        state_ = state::complete;
    }
}

void request_serializer::reset() {
    state_ = state::start_line;
    buffer_.clear();
    buffer_pos_ = 0;
    total_written_ = 0;
}

// ============================================================================
// response_serializer implementation
// ============================================================================

response_serializer::response_serializer(const serializer_options& opts)
    : options_(opts) {
    buffer_.reserve(8192);
}

void response_serializer::set(const response& resp) {
    reset();
    build_output(resp);
}

void response_serializer::build_output(const response& resp) {
    buffer_.clear();
    buffer_pos_ = 0;

    // Build status line: HTTP/VERSION STATUS REASON
    buffer_ += to_string(resp.header().version());
    buffer_ += ' ';
    buffer_ += std::to_string(to_int(resp.header().status()));
    buffer_ += ' ';

    if (options_.include_reason) {
        buffer_ += resp.header().reason();
    }
    buffer_ += "\r\n";

    // Add headers
    format_headers(resp.header().fields(), buffer_);

    // End of headers
    buffer_ += "\r\n";

    // Add body if present
    if (!resp.body().empty()) {
        buffer_.append(resp.body().begin(), resp.body().end());
    }

    state_ = state::start_line;  // Ready to output
}

std::string_view response_serializer::next() {
    if (state_ == state::complete) {
        return {};
    }

    if (buffer_pos_ >= buffer_.size()) {
        state_ = state::complete;
        return {};
    }

    return std::string_view(buffer_).substr(buffer_pos_);
}

void response_serializer::consume(std::size_t bytes) {
    if (bytes == 0) return;

    buffer_pos_ += bytes;
    total_written_ += bytes;

    if (buffer_pos_ >= buffer_.size()) {
        state_ = state::complete;
    }
}

void response_serializer::reset() {
    state_ = state::start_line;
    buffer_.clear();
    buffer_pos_ = 0;
    total_written_ = 0;
}

// ============================================================================
// Utility functions
// ============================================================================

std::string serialize(const request& req) {
    std::string result;

    // Start line
    result += to_string(req.header().method());
    result += ' ';
    result += req.header().target();
    result += ' ';
    result += to_string(req.header().version());
    result += "\r\n";

    // Headers
    format_headers(req.header().fields(), result);

    // End of headers
    result += "\r\n";

    // Body
    if (!req.body().empty()) {
        result.append(req.body().begin(), req.body().end());
    }

    return result;
}

std::string serialize(const response& resp) {
    std::string result;

    // Status line
    result += to_string(resp.header().version());
    result += ' ';
    result += std::to_string(to_int(resp.header().status()));
    result += ' ';
    result += resp.header().reason();
    result += "\r\n";

    // Headers
    format_headers(resp.header().fields(), result);

    // End of headers
    result += "\r\n";

    // Body
    if (!resp.body().empty()) {
        result.append(resp.body().begin(), resp.body().end());
    }

    return result;
}

std::vector<const_buffer> to_buffers(const request& req) {
    std::vector<const_buffer> buffers;

    // Build the header part
    std::string header;
    header += to_string(req.header().method());
    header += ' ';
    header += req.header().target();
    header += ' ';
    header += to_string(req.header().version());
    header += "\r\n";

    for (const auto& field : req.header().fields()) {
        header += field.name;
        header += ": ";
        header += field.value;
        header += "\r\n";
    }
    header += "\r\n";

    // Add header buffer - use std::string_view constructor
    buffers.emplace_back(std::string_view(header));

    // Add body buffer if present
    if (!req.body().empty()) {
        buffers.emplace_back(req.body().data(), req.body().size());
    }

    return buffers;
}

std::vector<const_buffer> to_buffers(const response& resp) {
    std::vector<const_buffer> buffers;

    // Build the header part
    std::string header;
    header += to_string(resp.header().version());
    header += ' ';
    header += std::to_string(to_int(resp.header().status()));
    header += ' ';
    header += resp.header().reason();
    header += "\r\n";

    for (const auto& field : resp.header().fields()) {
        header += field.name;
        header += ": ";
        header += field.value;
        header += "\r\n";
    }
    header += "\r\n";

    // Add header buffer - use std::string_view constructor
    buffers.emplace_back(std::string_view(header));

    // Add body buffer if present
    if (!resp.body().empty()) {
        buffers.emplace_back(resp.body().data(), resp.body().size());
    }

    return buffers;
}

} // namespace http
} // namespace mini_http

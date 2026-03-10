/**
 * @file serializer.hpp
 * @brief HTTP message serializer
 *
 * This file provides serializers for converting HTTP message objects to wire format.
 */

#ifndef MINI_HTTP_HTTP_SERIALIZER_HPP
#define MINI_HTTP_HTTP_SERIALIZER_HPP

#include "message.hpp"

#include "../core/buffer.hpp"

#include <cstddef>
#include <string_view>

namespace mini_http {
namespace http {

// ============================================================================
// Serializer configuration
// ============================================================================

/**
 * @brief Serializer configuration options
 */
struct serializer_options {
    /// Use CRLF line endings (default: true)
    bool use_crlf = true;

    /// Include reason phrase in response (default: true)
    bool include_reason = true;

    /// Maximum size for serialized output (default: 100MB)
    std::size_t max_output_size = 104857600;
};

// ============================================================================
// Request serializer
// ============================================================================

/**
 * @brief HTTP request serializer
 *
 * Serializes a request object to wire format incrementally.
 */
class request_serializer {
public:
    explicit request_serializer(const serializer_options& opts = serializer_options{});
    ~request_serializer() = default;

    request_serializer(const request_serializer&) = delete;
    request_serializer& operator=(const request_serializer&) = delete;
    request_serializer(request_serializer&&) noexcept = default;
    request_serializer& operator=(request_serializer&&) noexcept = default;

    /**
     * @brief Set the request to serialize
     */
    void set(const request& req);

    /**
     * @brief Check if serialization is complete
     */
    [[nodiscard]] bool is_complete() const noexcept {
        return state_ == state::complete;
    }

    /**
     * @brief Get the next chunk of serialized data
     *
     * Returns a string_view into internal buffer. The view is valid until
     * the next call to consume() or until the serializer is destroyed.
     *
     * @return Empty view if complete or error
     */
    [[nodiscard]] std::string_view next();

    /**
     * @brief Consume bytes from the output buffer
     *
     * Call this after sending the data returned by next().
     *
     * @param bytes Number of bytes consumed
     */
    void consume(std::size_t bytes);

    /**
     * @brief Get total bytes written
     */
    [[nodiscard]] std::size_t bytes_written() const noexcept {
        return total_written_;
    }

    /**
     * @brief Reset the serializer
     */
    void reset();

private:
    enum class state {
        start_line,
        headers,
        body,
        complete
    };

    void build_output(const request& req);

    serializer_options options_;
    state state_ = state::start_line;
    std::string buffer_;
    std::size_t buffer_pos_ = 0;
    std::size_t total_written_ = 0;
};

// ============================================================================
// Response serializer
// ============================================================================

/**
 * @brief HTTP response serializer
 *
 * Serializes a response object to wire format incrementally.
 */
class response_serializer {
public:
    explicit response_serializer(const serializer_options& opts = serializer_options{});
    ~response_serializer() = default;

    response_serializer(const response_serializer&) = delete;
    response_serializer& operator=(const response_serializer&) = delete;
    response_serializer(response_serializer&&) noexcept = default;
    response_serializer& operator=(response_serializer&&) noexcept = default;

    /**
     * @brief Set the response to serialize
     */
    void set(const response& resp);

    /**
     * @brief Check if serialization is complete
     */
    [[nodiscard]] bool is_complete() const noexcept {
        return state_ == state::complete;
    }

    /**
     * @brief Get the next chunk of serialized data
     */
    [[nodiscard]] std::string_view next();

    /**
     * @brief Consume bytes from the output buffer
     */
    void consume(std::size_t bytes);

    /**
     * @brief Get total bytes written
     */
    [[nodiscard]] std::size_t bytes_written() const noexcept {
        return total_written_;
    }

    /**
     * @brief Reset the serializer
     */
    void reset();

private:
    enum class state {
        start_line,
        headers,
        body,
        complete
    };

    void build_output(const response& resp);

    serializer_options options_;
    state state_ = state::start_line;
    std::string buffer_;
    std::size_t buffer_pos_ = 0;
    std::size_t total_written_ = 0;
};

// ============================================================================
// Utility functions
// ============================================================================

/**
 * @brief Serialize a request to a string
 */
[[nodiscard]] std::string serialize(const request& req);

/**
 * @brief Serialize a response to a string
 */
[[nodiscard]] std::string serialize(const response& resp);

/**
 * @brief Serialize a request to a buffer sequence
 */
[[nodiscard]] std::vector<const_buffer> to_buffers(const request& req);

/**
 * @brief Serialize a response to a buffer sequence
 */
[[nodiscard]] std::vector<const_buffer> to_buffers(const response& resp);

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_SERIALIZER_HPP

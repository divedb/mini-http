/**
 * @file buffer.hpp
 * @brief Buffer utilities for mini_http
 *
 * This file provides buffer abstractions and utilities for efficient
 * data handling throughout the library.
 */

#ifndef MINI_HTTP_CORE_BUFFER_HPP
#define MINI_HTTP_CORE_BUFFER_HPP

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace mini_http {

/**
 * @brief A mutable buffer view
 *
 * Represents a contiguous sequence of bytes that can be modified.
 * This is a lightweight wrapper around std::span<std::byte>.
 */
class mutable_buffer {
public:
    /// Construct an empty buffer
    mutable_buffer() noexcept = default;

    /// Construct from a pointer and size
    mutable_buffer(void* data, std::size_t size) noexcept
        : data_(static_cast<std::byte*>(data)), size_(size) {}

    /// Construct from a span
    explicit mutable_buffer(std::span<std::byte> s) noexcept
        : data_(s.data()), size_(s.size()) {}

    /// Construct from a span of char
    explicit mutable_buffer(std::span<char> s) noexcept
        : data_(reinterpret_cast<std::byte*>(s.data())), size_(s.size()) {}

    /// Get the underlying pointer
    [[nodiscard]] std::byte* data() const noexcept { return data_; }

    /// Get the size of the buffer
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    /// Check if the buffer is empty
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    /// Convert to std::span<std::byte>
    [[nodiscard]] std::span<std::byte> span() const noexcept {
        return {data_, size_};
    }

    /// Convert to std::span<char>
    [[nodiscard]] std::span<char> char_span() const noexcept {
        return {reinterpret_cast<char*>(data_), size_};
    }

    /// Get a sub-buffer starting at offset with given size
    [[nodiscard]] mutable_buffer subbuf(std::size_t offset, std::size_t size) const noexcept {
        if (offset >= size_) {
            return {};
        }
        return {data_ + offset, std::min(size, size_ - offset)};
    }

    /// Get a sub-buffer starting at offset to the end
    [[nodiscard]] mutable_buffer subbuf(std::size_t offset) const noexcept {
        if (offset >= size_) {
            return {};
        }
        return {data_ + offset, size_ - offset};
    }

private:
    std::byte* data_ = nullptr;
    std::size_t size_ = 0;
};

/**
 * @brief A const buffer view
 *
 * Represents a contiguous sequence of bytes that cannot be modified.
 */
class const_buffer {
public:
    /// Construct an empty buffer
    const_buffer() noexcept = default;

    /// Construct from a pointer and size
    const_buffer(const void* data, std::size_t size) noexcept
        : data_(static_cast<const std::byte*>(data)), size_(size) {}

    /// Construct from a span
    explicit const_buffer(std::span<const std::byte> s) noexcept
        : data_(s.data()), size_(s.size()) {}

    /// Construct from a span of char
    explicit const_buffer(std::span<const char> s) noexcept
        : data_(reinterpret_cast<const std::byte*>(s.data())), size_(s.size()) {}

    /// Construct from a string_view
    explicit const_buffer(std::string_view sv) noexcept
        : data_(reinterpret_cast<const std::byte*>(sv.data())), size_(sv.size()) {}

    /// Construct from a mutable_buffer
    const_buffer(mutable_buffer b) noexcept  // NOLINT: allow implicit conversion
        : data_(b.data()), size_(b.size()) {}

    /// Get the underlying pointer
    [[nodiscard]] const std::byte* data() const noexcept { return data_; }

    /// Get the size of the buffer
    [[nodiscard]] std::size_t size() const noexcept { return size_; }

    /// Check if the buffer is empty
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    /// Convert to std::span<const std::byte>
    [[nodiscard]] std::span<const std::byte> span() const noexcept {
        return {data_, size_};
    }

    /// Convert to std::span<const char>
    [[nodiscard]] std::span<const char> char_span() const noexcept {
        return {reinterpret_cast<const char*>(data_), size_};
    }

    /// Convert to string_view
    [[nodiscard]] std::string_view string_view() const noexcept {
        return {reinterpret_cast<const char*>(data_), size_};
    }

    /// Get a sub-buffer starting at offset with given size
    [[nodiscard]] const_buffer subbuf(std::size_t offset, std::size_t size) const noexcept {
        if (offset >= size_) {
            return {};
        }
        return {data_ + offset, std::min(size, size_ - offset)};
    }

    /// Get a sub-buffer starting at offset to the end
    [[nodiscard]] const_buffer subbuf(std::size_t offset) const noexcept {
        if (offset >= size_) {
            return {};
        }
        return {data_ + offset, size_ - offset};
    }

private:
    const std::byte* data_ = nullptr;
    std::size_t size_ = 0;
};

/**
 * @brief A simple flat buffer with dynamic size
 *
 * A contiguous buffer that can grow as needed. Designed for use
 * with network operations where data arrives incrementally.
 */
class flat_buffer {
public:
    /// Default constructor
    flat_buffer() = default;

    /// Construct with initial capacity
    explicit flat_buffer(std::size_t capacity) {
        buffer_.reserve(capacity);
    }

    /// Get the readable data
    [[nodiscard]] const_buffer data() const noexcept {
        return {buffer_.data() + read_pos_, size()};
    }

    /// Get the number of readable bytes
    [[nodiscard]] std::size_t size() const noexcept {
        return write_pos_ - read_pos_;
    }

    /// Check if buffer is empty
    [[nodiscard]] bool empty() const noexcept {
        return read_pos_ == write_pos_;
    }

    /// Get total capacity
    [[nodiscard]] std::size_t capacity() const noexcept {
        return buffer_.capacity();
    }

    /// Get a mutable buffer for writing
    [[nodiscard]] mutable_buffer prepare(std::size_t size) {
        // Ensure we have enough space
        if (buffer_.size() < write_pos_ + size) {
            buffer_.resize(write_pos_ + size);
        }
        return {buffer_.data() + write_pos_, size};
    }

    /// Commit written bytes
    void commit(std::size_t size) noexcept {
        write_pos_ += std::min(size, buffer_.size() - write_pos_);
    }

    /// Consume read bytes
    void consume(std::size_t size) noexcept {
        read_pos_ += std::min(size, this->size());
        if (read_pos_ == write_pos_) {
            clear();
        }
    }

    /// Clear all data
    void clear() noexcept {
        read_pos_ = 0;
        write_pos_ = 0;
        buffer_.clear();
    }

    /// Shrink buffer to fit current data
    void shrink_to_fit() {
        if (read_pos_ > 0) {
            // Move unread data to the beginning
            std::memmove(buffer_.data(), buffer_.data() + read_pos_, size());
            write_pos_ -= read_pos_;
            read_pos_ = 0;
        }
        buffer_.resize(write_pos_);
        buffer_.shrink_to_fit();
    }

    /// Write data to the buffer
    void write(const void* data, std::size_t size) {
        auto buf = prepare(size);
        std::memcpy(buf.data(), data, size);
        commit(size);
    }

    /// Write a string_view to the buffer
    void write(std::string_view sv) {
        write(sv.data(), sv.size());
    }

    /// Read data from the buffer (copies, doesn't consume)
    [[nodiscard]] std::size_t read(void* dest, std::size_t size) const noexcept {
        const auto to_read = std::min(size, this->size());
        std::memcpy(dest, buffer_.data() + read_pos_, to_read);
        return to_read;
    }

    /// Get the underlying vector (for advanced use)
    [[nodiscard]] std::vector<std::byte>& underlying() noexcept {
        return buffer_;
    }

    [[nodiscard]] const std::vector<std::byte>& underlying() const noexcept {
        return buffer_;
    }

private:
    std::vector<std::byte> buffer_;
    std::size_t read_pos_ = 0;
    std::size_t write_pos_ = 0;
};

/**
 * @brief A buffer that can hold multiple non-contiguous sequences
 *
 * Useful for scatter/gather I/O operations.
 */
class multi_buffer {
public:
    /// Buffer element type
    using buffer_type = std::vector<std::byte>;

    /// Default constructor
    multi_buffer() = default;

    /// Get total readable size
    [[nodiscard]] std::size_t size() const noexcept {
        return total_size_;
    }

    /// Check if empty
    [[nodiscard]] bool empty() const noexcept {
        return total_size_ == 0;
    }

    /// Add a buffer to the sequence
    void push_back(const void* data, std::size_t size) {
        if (size == 0) return;

        buffer_type buf(size);
        std::memcpy(buf.data(), data, size);
        buffers_.push_back(std::move(buf));
        total_size_ += size;
    }

    /// Add a string to the sequence
    void push_back(std::string_view sv) {
        push_back(sv.data(), sv.size());
    }

    /// Add a vector of bytes
    void push_back(buffer_type buf) {
        total_size_ += buf.size();
        buffers_.push_back(std::move(buf));
    }

    /// Get all buffers
    [[nodiscard]] const std::vector<buffer_type>& buffers() const noexcept {
        return buffers_;
    }

    /// Clear all buffers
    void clear() {
        buffers_.clear();
        total_size_ = 0;
    }

    /// Flatten all buffers into a single contiguous buffer
    [[nodiscard]] buffer_type flatten() const {
        buffer_type result;
        result.reserve(total_size_);
        for (const auto& buf : buffers_) {
            result.insert(result.end(), buf.begin(), buf.end());
        }
        return result;
    }

private:
    std::vector<buffer_type> buffers_;
    std::size_t total_size_ = 0;
};

// ============================================================================
// Utility functions
// ============================================================================

/**
 * @brief Copy data from one buffer to another
 *
 * @param src Source buffer
 * @param dest Destination buffer
 * @return Number of bytes copied
 */
inline std::size_t buffer_copy(mutable_buffer dest, const_buffer src) noexcept {
    const auto to_copy = std::min(dest.size(), src.size());
    if (to_copy > 0) {
        std::memcpy(dest.data(), src.data(), to_copy);
    }
    return to_copy;
}

/**
 * @brief Create a const_buffer from a string literal
 */
inline const_buffer buffer(std::string_view sv) noexcept {
    return const_buffer(sv);
}

/**
 * @brief Create a mutable_buffer from a vector
 */
inline mutable_buffer buffer(std::vector<char>& v) noexcept {
    return mutable_buffer(v.data(), v.size());
}

/**
 * @brief Create a const_buffer from a vector
 */
inline const_buffer buffer(const std::vector<char>& v) noexcept {
    return const_buffer(v.data(), v.size());
}

/**
 * @brief Create a mutable_buffer from a string
 */
inline mutable_buffer buffer(std::string& s) noexcept {
    return mutable_buffer(s.data(), s.size());
}

/**
 * @brief Create a const_buffer from a string
 */
inline const_buffer buffer(const std::string& s) noexcept {
    return const_buffer(s.data(), s.size());
}

} // namespace mini_http

#endif // MINI_HTTP_CORE_BUFFER_HPP

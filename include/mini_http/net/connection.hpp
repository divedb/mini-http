/**
 * @file connection.hpp
 * @brief TCP connection wrapper
 */

#ifndef MINI_HTTP_NET_CONNECTION_HPP
#define MINI_HTTP_NET_CONNECTION_HPP

#include "../core/buffer.hpp"

#include <asio.hpp>

#include <cstddef>
#include <functional>
#include <memory>
#include <string_view>
#include <vector>

namespace mini_http {
namespace net {

/**
 * @brief TCP connection wrapper
 *
 * Wraps asio::ip::tcp::socket with read/write operations and buffer management.
 */
class connection : public std::enable_shared_from_this<connection> {
public:
    using socket_type = asio::ip::tcp::socket;
    using endpoint_type = asio::ip::tcp::endpoint;

    /// Read handler type
    using read_handler = std::function<void(std::error_code ec, std::size_t bytes_transferred)>;

    /// Write handler type
    using write_handler = std::function<void(std::error_code ec, std::size_t bytes_transferred)>;

    /// Construct a connection with an io_context
    explicit connection(asio::io_context& ioc)
        : socket_(ioc), read_buffer_(8192) {}

    /// Construct from an existing socket
    explicit connection(socket_type&& sock)
        : socket_(std::move(sock)), read_buffer_(8192) {}

    /// Get the underlying socket
    [[nodiscard]] socket_type& socket() noexcept { return socket_; }

    /// Get the underlying socket (const)
    [[nodiscard]] const socket_type& socket() const noexcept { return socket_; }

    /// Check if the socket is open
    [[nodiscard]] bool is_open() const noexcept { return socket_.is_open(); }

    /// Get the remote endpoint
    [[nodiscard]] endpoint_type remote_endpoint() const {
        return socket_.remote_endpoint();
    }

    /// Get the local endpoint
    [[nodiscard]] endpoint_type local_endpoint() const {
        return socket_.local_endpoint();
    }

    /// Close the connection
    void close() {
        if (socket_.is_open()) {
            std::error_code ec;
            socket_.close(ec);
        }
    }

    /// Shutdown the connection
    void shutdown(asio::socket_base::shutdown_type what) {
        if (socket_.is_open()) {
            std::error_code ec;
            socket_.shutdown(what, ec);
        }
    }

    // =========================================================================
    // Synchronous operations
    // =========================================================================

    /// Read some data into the buffer
    [[nodiscard]] std::size_t read_some(mutable_buffer buf, std::error_code& ec) {
        return socket_.read_some(asio::buffer(buf.data(), buf.size()), ec);
    }

    /// Write some data to the socket
    [[nodiscard]] std::size_t write_some(const_buffer buf, std::error_code& ec) {
        return socket_.write_some(asio::buffer(buf.data(), buf.size()), ec);
    }

    /// Read until the buffer is full
    [[nodiscard]] std::size_t read(mutable_buffer buf, std::error_code& ec) {
        return asio::read(socket_, asio::buffer(buf.data(), buf.size()), ec);
    }

    /// Write all data in the buffer
    [[nodiscard]] std::size_t write(const_buffer buf, std::error_code& ec) {
        return asio::write(socket_, asio::buffer(buf.data(), buf.size()), ec);
    }

    // =========================================================================
    // Asynchronous operations
    // =========================================================================

    /// Async read some data
    template <typename Handler>
    void async_read_some(mutable_buffer buf, Handler&& handler) {
        socket_.async_read_some(
            asio::buffer(buf.data(), buf.size()),
            std::forward<Handler>(handler)
        );
    }

    /// Async write some data
    template <typename Handler>
    void async_write_some(const_buffer buf, Handler&& handler) {
        socket_.async_write_some(
            asio::buffer(buf.data(), buf.size()),
            std::forward<Handler>(handler)
        );
    }

    /// Async read into the internal buffer
    template <typename Handler>
    void async_read(Handler&& handler) {
        auto self = shared_from_this();
        socket_.async_read_some(
            asio::buffer(read_buffer_),
            [self, handler = std::forward<Handler>(handler)]
            (std::error_code ec, std::size_t bytes_transferred) mutable {
                handler(ec, bytes_transferred);
            }
        );
    }

    /// Async write a buffer sequence
    template <typename BufferSequence, typename Handler>
    void async_write(const BufferSequence& buffers, Handler&& handler) {
        auto self = shared_from_this();
        asio::async_write(
            socket_,
            buffers,
            [self, handler = std::forward<Handler>(handler)]
            (std::error_code ec, std::size_t bytes_transferred) mutable {
                handler(ec, bytes_transferred);
            }
        );
    }

    /// Async write a string_view
    template <typename Handler>
    void async_write(std::string_view data, Handler&& handler) {
        async_write(asio::buffer(data.data(), data.size()), std::forward<Handler>(handler));
    }

    // =========================================================================
    // Buffer access
    // =========================================================================

    /// Get the read buffer
    [[nodiscard]] std::vector<char>& read_buffer() noexcept { return read_buffer_; }

    /// Get the read buffer (const)
    [[nodiscard]] const std::vector<char>& read_buffer() const noexcept { return read_buffer_; }

    /// Get read buffer data as string_view
    [[nodiscard]] std::string_view read_data(std::size_t offset = 0) const noexcept {
        return std::string_view(read_buffer_.data() + offset, read_buffer_.size() - offset);
    }

    /// Clear the read buffer
    void clear_read_buffer() { read_buffer_.clear(); }

    /// Reserve read buffer capacity
    void reserve_read_buffer(std::size_t size) { read_buffer_.reserve(size); }

    // =========================================================================
    // Socket options
    // =========================================================================

    /// Set socket option
    template <typename Option>
    void set_option(const Option& option) {
        socket_.set_option(option);
    }

    /// Get socket option
    template <typename Option>
    [[nodiscard]] Option get_option() const {
        Option option;
        socket_.get_option(option);
        return option;
    }

    /// Enable TCP no-delay (disable Nagle's algorithm)
    void set_no_delay(bool enable = true) {
        set_option(asio::ip::tcp::no_delay(enable));
    }

    /// Enable keep-alive
    void set_keep_alive(bool enable = true) {
        set_option(asio::socket_base::keep_alive(enable));
    }

    /// Get the io_context
    [[nodiscard]] asio::io_context& get_io_context() {
        // io_context inherits from execution_context, so this cast is safe
        return *static_cast<asio::io_context*>(
            static_cast<void*>(&socket_.get_executor().context()));
    }

private:
    socket_type socket_;
    std::vector<char> read_buffer_;
};

} // namespace net
} // namespace mini_http

#endif // MINI_HTTP_NET_CONNECTION_HPP

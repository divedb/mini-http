/**
 * @file session.hpp
 * @brief HTTP session management
 *
 * Manages a complete HTTP session with request parsing and response serialization.
 */

#ifndef MINI_HTTP_NET_SESSION_HPP
#define MINI_HTTP_NET_SESSION_HPP

#include "../http/message.hpp"
#include "../http/parser.hpp"
#include "../http/serializer.hpp"

#include "connection.hpp"

#include <functional>
#include <memory>

namespace mini_http {
namespace net {

/**
 * @brief HTTP session callback interface
 */
class session_handler {
public:
    virtual ~session_handler() = default;

    /// Called when a request is received
    virtual void on_request(std::shared_ptr<class session> sess, http::request req) = 0;

    /// Called when an error occurs
    virtual void on_error(std::shared_ptr<class session> sess, std::error_code ec) = 0;

    /// Called when the session is closed
    virtual void on_close(std::shared_ptr<class session> sess) = 0;
};

/**
 * @brief HTTP session
 *
 * Manages reading HTTP requests and writing responses over a connection.
 */
class session : public std::enable_shared_from_this<session> {
public:
    /// Request handler type
    using request_handler = std::function<void(std::shared_ptr<session>, http::request)>;

    /// Error handler type
    using error_handler = std::function<void(std::shared_ptr<session>, std::error_code)>;

    /// Close handler type
    using close_handler = std::function<void(std::shared_ptr<session>)>;

    /// Construct a session from a connection
    explicit session(std::shared_ptr<connection> conn)
        : connection_(std::move(conn))
        , parser_(http::parser_options{}) {}

    /// Construct a session from a socket
    explicit session(asio::io_context& ioc)
        : connection_(std::make_shared<connection>(ioc))
        , parser_(http::parser_options{}) {}

    /// Get the underlying connection
    [[nodiscard]] std::shared_ptr<connection> get_connection() const noexcept {
        return connection_;
    }

    /// Get the remote endpoint
    [[nodiscard]] asio::ip::tcp::endpoint remote_endpoint() const {
        return connection_->remote_endpoint();
    }

    /// Check if the session is open
    [[nodiscard]] bool is_open() const noexcept {
        return connection_ && connection_->is_open();
    }

    /// Close the session
    void close() {
        if (connection_) {
            connection_->close();
        }
        if (close_cb_) {
            close_cb_(shared_from_this());
        }
    }

    // =========================================================================
    // Request handling
    // =========================================================================

    /// Set the request handler
    void on_request(request_handler handler) {
        request_cb_ = std::move(handler);
    }

    /// Set the error handler
    void on_error(error_handler handler) {
        error_cb_ = std::move(handler);
    }

    /// Set the close handler
    void on_close(close_handler handler) {
        close_cb_ = std::move(handler);
    }

    /// Start reading requests
    void start() {
        do_read();
    }

    // =========================================================================
    // Response sending
    // =========================================================================

    /// Send a response
    void send_response(const http::response& resp) {
        auto self = shared_from_this();
        serializer_.set(resp);

        do_write();
    }

    /// Send a response and close the connection
    void send_response_and_close(const http::response& resp) {
        keep_alive_ = false;
        send_response(resp);
    }

    /// Send a simple text response
    void send_text(http::status status, std::string_view text) {
        http::response resp(status);
        resp.header().content_type("text/plain");
        resp.header().content_length(text.size());
        resp.body().assign(text.begin(), text.end());
        send_response(resp);
    }

    /// Send a simple HTML response
    void send_html(http::status status, std::string_view html) {
        http::response resp(status);
        resp.header().content_type("text/html");
        resp.header().content_length(html.size());
        resp.body().assign(html.begin(), html.end());
        send_response(resp);
    }

    /// Send a 404 Not Found response
    void send_404() {
        send_text(http::status::not_found, "Not Found");
    }

    /// Send a 500 Internal Server Error response
    void send_500(std::string_view message = "Internal Server Error") {
        send_text(http::status::internal_server_error, message);
    }

    // =========================================================================
    // Configuration
    // =========================================================================

    /// Get the parser options
    [[nodiscard]] const http::parser_options& parser_options() const noexcept {
        return parser_.options();
    }

    /// Set the parser options (must be called before start())
    void set_parser_options(const http::parser_options& opts) {
        parser_ = http::request_parser(opts);
    }

    /// Check if keep-alive is enabled
    [[nodiscard]] bool keep_alive() const noexcept {
        return keep_alive_;
    }

    /// Set keep-alive mode
    void set_keep_alive(bool keep) noexcept {
        keep_alive_ = keep;
    }

private:
    void do_read() {
        auto self = shared_from_this();

        connection_->async_read(
            [this, self](std::error_code ec, std::size_t bytes_transferred) {
                if (ec) {
                    if (error_cb_) {
                        error_cb_(self, ec);
                    }
                    return;
                }

                // Parse the received data
                auto data = connection_->read_data(0).substr(0, bytes_transferred);
                auto result = parser_.consume(data);

                if (!result) {
                    if (error_cb_) {
                        error_cb_(self, result.error());
                    }
                    return;
                }

                // Check if request is complete
                if (parser_.is_complete()) {
                    auto req_result = parser_.release();
                    if (req_result) {
                        // Determine keep-alive
                        keep_alive_ = req_result->header().keep_alive() &&
                                      req_result->header().version() == http::version::http_1_1;

                        if (request_cb_) {
                            request_cb_(self, std::move(*req_result));
                        }
                    }
                    parser_.reset();
                } else if (!parser_.is_error()) {
                    // Need more data
                    do_read();
                }
            });
    }

    void do_write() {
        auto self = shared_from_this();

        auto data = serializer_.next();
        if (data.empty()) {
            // Serialization complete
            serializer_.reset();

            if (keep_alive_) {
                // Continue reading for next request
                do_read();
            } else {
                close();
            }
            return;
        }

        connection_->async_write(
            asio::buffer(data.data(), data.size()),
            [this, self](std::error_code ec, std::size_t bytes_transferred) {
                if (ec) {
                    if (error_cb_) {
                        error_cb_(self, ec);
                    }
                    close();
                    return;
                }

                serializer_.consume(bytes_transferred);
                do_write();
            });
    }

    std::shared_ptr<connection> connection_;
    http::request_parser parser_;
    http::response_serializer serializer_;
    request_handler request_cb_;
    error_handler error_cb_;
    close_handler close_cb_;
    bool keep_alive_ = false;
};

} // namespace net
} // namespace mini_http

#endif // MINI_HTTP_NET_SESSION_HPP

/**
 * @file acceptor.hpp
 * @brief TCP acceptor for incoming connections
 */

#ifndef MINI_HTTP_NET_ACCEPTOR_HPP
#define MINI_HTTP_NET_ACCEPTOR_HPP

#include <asio.hpp>

#include <functional>
#include <memory>

namespace mini_http {
namespace net {

// Forward declaration
class connection;

/**
 * @brief TCP acceptor for incoming connections
 *
 * Wraps asio::ip::tcp::acceptor with a simpler interface.
 */
class acceptor : public std::enable_shared_from_this<acceptor> {
public:
    using endpoint_type = asio::ip::tcp::endpoint;
    using protocol_type = asio::ip::tcp;
    using socket_type = asio::ip::tcp::socket;
    using acceptor_type = asio::ip::tcp::acceptor;

    /// Callback type for new connections
    using accept_handler = std::function<void(std::error_code ec, std::shared_ptr<connection> conn)>;

    /// Default constructor
    acceptor() = default;

    /// Construct an acceptor bound to an endpoint
    explicit acceptor(asio::io_context& ioc, const endpoint_type& endpoint)
        : acceptor_(std::make_unique<acceptor_type>(ioc, endpoint)) {}

    /// Construct from an existing acceptor
    explicit acceptor(acceptor_type&& acc)
        : acceptor_(std::make_unique<acceptor_type>(std::move(acc))) {}

    /// Check if the acceptor is open
    [[nodiscard]] bool is_open() const noexcept {
        return acceptor_ && acceptor_->is_open();
    }

    /// Get the local endpoint
    [[nodiscard]] endpoint_type local_endpoint() const {
        return acceptor_->local_endpoint();
    }

    /// Open the acceptor
    void open(const protocol_type& protocol = protocol_type::v4()) {
        if (!acceptor_) {
            throw std::logic_error("acceptor not initialized");
        }
        acceptor_->open(protocol);
    }

    /// Bind to an endpoint
    void bind(const endpoint_type& endpoint) {
        if (!acceptor_) {
            throw std::logic_error("acceptor not initialized");
        }
        acceptor_->bind(endpoint);
    }

    /// Start listening for connections
    void listen(int backlog = acceptor_type::max_listen_connections) {
        if (!acceptor_) {
            throw std::logic_error("acceptor not initialized");
        }
        acceptor_->listen(backlog);
    }

    /// Set socket option
    template <typename Option>
    void set_option(const Option& option) {
        if (!acceptor_) {
            throw std::logic_error("acceptor not initialized");
        }
        acceptor_->set_option(option);
    }

    /// Accept a connection synchronously
    [[nodiscard]] std::shared_ptr<connection> accept();

    /// Accept a connection asynchronously
    template <typename Handler>
    void async_accept(Handler&& handler) {
        if (!acceptor_) {
            asio::post(acceptor_->get_executor(),
                [h = std::forward<Handler>(handler)]() mutable {
                    h(std::make_error_code(std::errc::invalid_argument), nullptr);
                });
            return;
        }

        auto self = shared_from_this();
        auto sock = std::make_shared<socket_type>(acceptor_->get_executor());

        acceptor_->async_accept(*sock,
            [self, sock, h = std::forward<Handler>(handler)]
            (std::error_code ec) mutable {
                if (ec) {
                    h(ec, nullptr);
                } else {
                    auto conn = std::make_shared<connection>(std::move(*sock));
                    h(ec, conn);
                }
            });
    }

    /// Close the acceptor
    void close() {
        if (acceptor_) {
            std::error_code ec;
            acceptor_->close(ec);
        }
    }

    /// Release ownership of the underlying acceptor
    [[nodiscard]] std::unique_ptr<acceptor_type> release() {
        return std::move(acceptor_);
    }

    /// Get the io_context
    [[nodiscard]] asio::io_context& get_io_context() {
        // io_context inherits from execution_context, so this cast is safe
        return *static_cast<asio::io_context*>(
            static_cast<void*>(&acceptor_->get_executor().context()));
    }

private:
    std::unique_ptr<acceptor_type> acceptor_;
};

} // namespace net
} // namespace mini_http

#endif // MINI_HTTP_NET_ACCEPTOR_HPP

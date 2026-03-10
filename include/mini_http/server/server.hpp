/**
 * @file server.hpp
 * @brief HTTP server
 */

#ifndef MINI_HTTP_SERVER_SERVER_HPP
#define MINI_HTTP_SERVER_SERVER_HPP

#include "router.hpp"

#include "../net/acceptor.hpp"
#include "../net/session.hpp"

#include <functional>
#include <memory>

namespace mini_http {
namespace server {

/**
 * @brief HTTP server configuration
 */
struct server_options {
    /// Number of IO threads (default: 1)
    std::size_t threads = 1;

    /// Server name for Server header (default: "mini_http/0.1.0")
    std::string server_name = "mini_http/0.1.0";

    /// Enable request logging (default: true)
    bool log_requests = true;

    /// Maximum request body size (default: 10MB)
    std::size_t max_body_size = 10485760;
};

/**
 * @brief HTTP server
 *
 * A simple HTTP server that accepts connections and routes requests.
 */
class server {
public:
    /// Default constructor
    server() = default;

    /// Construct with io_context
    explicit server(asio::io_context& ioc, const server_options& opts = server_options{})
        : ioc_(&ioc), options_(opts) {}

    /// Get the router
    [[nodiscard]] router& get_router() noexcept { return router_; }

    /// Get the router (const)
    [[nodiscard]] const router& get_router() const noexcept { return router_; }

    /// Get the server options
    [[nodiscard]] const server_options& options() const noexcept { return options_; }

    /// Set the server options
    void set_options(const server_options& opts) { options_ = opts; }

    // =========================================================================
    // Server control
    // =========================================================================

    /// Bind to an address and port
    void bind(const std::string& address, unsigned short port);

    /// Bind to any address on the given port
    void bind(unsigned short port) {
        bind("0.0.0.0", port);
    }

    /// Start accepting connections
    void start();

    /// Stop the server
    void stop();

    /// Check if the server is running
    [[nodiscard]] bool is_running() const noexcept {
        return acceptor_ && acceptor_->is_open();
    }

    /// Get the port the server is listening on
    [[nodiscard]] unsigned short port() const;

    // =========================================================================
    // Convenience methods
    // =========================================================================

    /// Register a GET route
    server& get(std::string_view path, request_handler handler) {
        router_.get(path, std::move(handler));
        return *this;
    }

    /// Register a POST route
    server& post(std::string_view path, request_handler handler) {
        router_.post(path, std::move(handler));
        return *this;
    }

    /// Register a PUT route
    server& put(std::string_view path, request_handler handler) {
        router_.put(path, std::move(handler));
        return *this;
    }

    /// Register a DELETE route
    server& del(std::string_view path, request_handler handler) {
        router_.del(path, std::move(handler));
        return *this;
    }

    /// Add middleware
    server& use(middleware m) {
        router_.use(std::move(m));
        return *this;
    }

private:
    void do_accept();
    void handle_session(std::shared_ptr<net::session> sess);

    asio::io_context* ioc_ = nullptr;
    std::shared_ptr<net::acceptor> acceptor_;
    router router_;
    server_options options_;
};

// ============================================================================
// Factory functions
// ============================================================================

/**
 * @brief Create a simple HTTP server
 */
[[nodiscard]] std::unique_ptr<server> make_server(
    asio::io_context& ioc,
    unsigned short port,
    const server_options& opts = server_options{}
);

} // namespace server
} // namespace mini_http

#endif // MINI_HTTP_SERVER_SERVER_HPP

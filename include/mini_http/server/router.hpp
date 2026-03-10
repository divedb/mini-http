/**
 * @file router.hpp
 * @brief HTTP request router
 */

#ifndef MINI_HTTP_SERVER_ROUTER_HPP
#define MINI_HTTP_SERVER_ROUTER_HPP

#include "handler.hpp"

#include "../http/message.hpp"

#include <functional>
#include <map>
#include <memory>
#include <regex>
#include <string>
#include <vector>

namespace mini_http {
namespace server {

/**
 * @brief Route match result
 */
struct route_match {
    bool matched = false;
    std::map<std::string, std::string> params;
    request_handler handler;
};

/**
 * @brief HTTP request router
 *
 * Routes requests to handlers based on method and path.
 * Supports path parameters like /users/:id.
 */
class router {
public:
    /// Route entry
    struct route_entry {
        http::method method;
        std::string pattern;
        std::regex regex;
        std::vector<std::string> param_names;
        request_handler handler;
    };

    /// Default constructor
    router() = default;

    // =========================================================================
    // Route registration
    // =========================================================================

    /// Register a handler for GET requests
    router& get(std::string_view path, request_handler handler);

    /// Register a handler for POST requests
    router& post(std::string_view path, request_handler handler);

    /// Register a handler for PUT requests
    router& put(std::string_view path, request_handler handler);

    /// Register a handler for DELETE requests
    router& del(std::string_view path, request_handler handler);

    /// Register a handler for HEAD requests
    router& head(std::string_view path, request_handler handler);

    /// Register a handler for OPTIONS requests
    router& options(std::string_view path, request_handler handler);

    /// Register a handler for any method
    router& any(std::string_view path, request_handler handler);

    /// Register a handler for a specific method
    router& add_route(http::method method, std::string_view path, request_handler handler);

    // =========================================================================
    // Middleware
    // =========================================================================

    /// Add middleware that runs before all routes
    router& use(middleware m);

    // =========================================================================
    // Route matching
    // =========================================================================

    /// Find a matching route
    [[nodiscard]] route_match match(http::method method, std::string_view path) const;

    /// Check if a route exists
    [[nodiscard]] bool has_route(http::method method, std::string_view path) const;

    // =========================================================================
    // Request handling
    // =========================================================================

    /// Handle a request (finds matching route and executes handler)
    void handle(std::shared_ptr<net::session> sess, http::request req);

    /// Set a default handler for unmatched routes
    void set_not_found_handler(request_handler handler);

    /// Get the not found handler
    [[nodiscard]] request_handler get_not_found_handler() const;

private:
    std::vector<route_entry> routes_;
    std::vector<middleware> middlewares_;
    request_handler not_found_handler_;

    static std::pair<std::regex, std::vector<std::string>> compile_pattern(std::string_view pattern);
};

// ============================================================================
// Route parameter helpers
// ============================================================================

/**
 * @brief Get a route parameter by name
 */
[[nodiscard]] inline std::string get_param(
    const std::map<std::string, std::string>& params,
    std::string_view name,
    std::string_view default_value = ""
) {
    auto it = params.find(std::string(name));
    if (it != params.end()) {
        return it->second;
    }
    return std::string(default_value);
}

} // namespace server
} // namespace mini_http

#endif // MINI_HTTP_SERVER_ROUTER_HPP

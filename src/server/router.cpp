/**
 * @file router.cpp
 * @brief HTTP request router implementation
 */

#include "mini_http/server/router.hpp"

namespace mini_http {
namespace server {

namespace {

// Check if a character needs to be escaped in a regex
bool needs_escape(char c) {
    return c == '.' || c == '^' || c == '$' || c == '|' || c == '(' ||
           c == ')' || c == '[' || c == ']' || c == '{' || c == '}' ||
           c == '*' || c == '+' || c == '?' || c == '\\';
}

} // anonymous namespace

// ============================================================================
// Route registration
// ============================================================================

router& router::get(std::string_view path, request_handler handler) {
    return add_route(http::method::get, path, std::move(handler));
}

router& router::post(std::string_view path, request_handler handler) {
    return add_route(http::method::post, path, std::move(handler));
}

router& router::put(std::string_view path, request_handler handler) {
    return add_route(http::method::put, path, std::move(handler));
}

router& router::del(std::string_view path, request_handler handler) {
    return add_route(http::method::del, path, std::move(handler));
}

router& router::head(std::string_view path, request_handler handler) {
    return add_route(http::method::head, path, std::move(handler));
}

router& router::options(std::string_view path, request_handler handler) {
    return add_route(http::method::options, path, std::move(handler));
}

router& router::any(std::string_view path, request_handler handler) {
    // Add for all methods
    add_route(http::method::get, path, handler);
    add_route(http::method::post, path, handler);
    add_route(http::method::put, path, handler);
    add_route(http::method::del, path, std::move(handler));
    add_route(http::method::head, path, handler);
    add_route(http::method::options, path, handler);
    return *this;
}

router& router::add_route(http::method method, std::string_view path, request_handler handler) {
    auto [regex, param_names] = compile_pattern(path);

    route_entry entry;
    entry.method = method;
    entry.pattern = std::string(path);
    entry.regex = std::move(regex);
    entry.param_names = std::move(param_names);
    entry.handler = std::move(handler);

    routes_.push_back(std::move(entry));
    return *this;
}

router& router::use(middleware m) {
    middlewares_.push_back(std::move(m));
    return *this;
}

// ============================================================================
// Pattern compilation
// ============================================================================

std::pair<std::regex, std::vector<std::string>> router::compile_pattern(std::string_view pattern) {
    std::vector<std::string> param_names;
    std::string regex_str;
    regex_str.reserve(pattern.size() * 2);

    regex_str += "^";

    std::string segment;
    for (std::size_t i = 0; i < pattern.size(); ++i) {
        char c = pattern[i];

        if (c == ':') {
            // Start of parameter
            if (!segment.empty()) {
                // Escape and add literal segment
                for (char ch : segment) {
                    if (needs_escape(ch)) {
                        regex_str += '\\';
                    }
                    regex_str += ch;
                }
                segment.clear();
            }

            // Read parameter name
            std::string param_name;
            ++i;
            while (i < pattern.size() && (std::isalnum(static_cast<unsigned char>(pattern[i])) || pattern[i] == '_')) {
                param_name += pattern[i];
                ++i;
            }
            --i;  // Back up one

            if (!param_name.empty()) {
                param_names.push_back(param_name);
                regex_str += "([^/]+)";
            }
        } else if (c == '*') {
            // Wildcard
            if (!segment.empty()) {
                for (char ch : segment) {
                    if (needs_escape(ch)) {
                        regex_str += '\\';
                    }
                    regex_str += ch;
                }
                segment.clear();
            }
            regex_str += "(.*)";
        } else {
            segment += c;
        }
    }

    if (!segment.empty()) {
        for (char ch : segment) {
            if (needs_escape(ch)) {
                regex_str += '\\';
            }
            regex_str += ch;
        }
    }

    regex_str += "$";

    return {std::regex(regex_str), param_names};
}

// ============================================================================
// Route matching
// ============================================================================

route_match router::match(http::method method, std::string_view path) const {
    route_match result;
    std::string path_str(path);

    for (const auto& route : routes_) {
        if (route.method != method) {
            continue;
        }

        std::smatch match;
        if (std::regex_match(path_str, match, route.regex)) {
            result.matched = true;
            result.handler = route.handler;

            // Extract parameters
            for (std::size_t i = 0; i < route.param_names.size() && i + 1 < match.size(); ++i) {
                result.params[route.param_names[i]] = match[i + 1].str();
            }

            return result;
        }
    }

    return result;
}

bool router::has_route(http::method method, std::string_view path) const {
    return match(method, path).matched;
}

// ============================================================================
// Request handling
// ============================================================================

void router::handle(std::shared_ptr<net::session> sess, http::request req) {
    auto m = match(req.header().method(), req.header().target());

    if (m.matched && m.handler) {
        // Apply middleware chain
        if (!middlewares_.empty()) {
            // Create a chain of middleware calls
            std::function<void()> chain;
            std::size_t index = 0;

            chain = [this, &index, &chain, &sess, &req, &m]() mutable {
                if (index < middlewares_.size()) {
                    auto& mw = middlewares_[index++];
                    mw(sess, req, [&chain](auto, auto) { chain(); });
                } else {
                    m.handler(sess, std::move(req));
                }
            };

            chain();
        } else {
            m.handler(sess, std::move(req));
        }
    } else if (not_found_handler_) {
        not_found_handler_(sess, std::move(req));
    } else {
        // Default 404 response
        sess->send_404();
    }
}

void router::set_not_found_handler(request_handler handler) {
    not_found_handler_ = std::move(handler);
}

request_handler router::get_not_found_handler() const {
    return not_found_handler_;
}

} // namespace server
} // namespace mini_http

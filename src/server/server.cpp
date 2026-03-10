/**
 * @file server.cpp
 * @brief HTTP server implementation
 */

#include "mini_http/server/server.hpp"

#include <iostream>

namespace mini_http {
namespace server {

void server::bind(const std::string& address, unsigned short port) {
    if (!ioc_) {
        throw std::logic_error("server not initialized with io_context");
    }

    asio::ip::tcp::resolver resolver(*ioc_);
    auto endpoints = resolver.resolve(address, std::to_string(port));

    asio::ip::tcp::endpoint endpoint = endpoints.begin()->endpoint();
    acceptor_ = std::make_shared<net::acceptor>(*ioc_, endpoint);
}

void server::start() {
    if (!acceptor_ || !acceptor_->is_open()) {
        throw std::logic_error("server not bound to an address");
    }

    do_accept();
}

void server::stop() {
    if (acceptor_) {
        acceptor_->close();
    }
}

unsigned short server::port() const {
    if (acceptor_) {
        return acceptor_->local_endpoint().port();
    }
    return 0;
}

void server::do_accept() {
    if (!acceptor_) return;

    auto self = this;
    acceptor_->async_accept([self](std::error_code ec, std::shared_ptr<net::connection> conn) {
        if (ec) {
            if (ec != asio::error::operation_aborted) {
                std::cerr << "Accept error: " << ec.message() << "\n";
            }
            return;
        }

        // Create session
        auto sess = std::make_shared<net::session>(std::move(conn));

        // Set parser options
        http::parser_options opts;
        opts.max_body_size = self->options_.max_body_size;
        sess->set_parser_options(opts);

        self->handle_session(sess);

        // Accept next connection
        self->do_accept();
    });
}

void server::handle_session(std::shared_ptr<net::session> sess) {
    auto self = this;

    sess->on_request([self](std::shared_ptr<net::session> s, http::request req) {
        if (self->options_.log_requests) {
            std::cout << http::to_string(req.header().method()) << " "
                      << req.header().target() << "\n";
        }
        self->router_.handle(std::move(s), std::move(req));
    });

    sess->on_error([](std::shared_ptr<net::session>, std::error_code ec) {
        std::cerr << "Session error: " << ec.message() << "\n";
    });

    sess->start();
}

std::unique_ptr<server> make_server(asio::io_context& ioc, unsigned short port, const server_options& opts) {
    auto srv = std::make_unique<server>(ioc, opts);
    srv->bind(port);
    return srv;
}

} // namespace server
} // namespace mini_http

/**
 * @file acceptor.cpp
 * @brief TCP acceptor implementation
 */

#include "mini_http/net/acceptor.hpp"
#include "mini_http/net/connection.hpp"

namespace mini_http {
namespace net {

std::shared_ptr<connection> acceptor::accept() {
    if (!acceptor_) {
        throw std::logic_error("acceptor not initialized");
    }

    socket_type sock(acceptor_->get_executor());
    std::error_code ec;
    acceptor_->accept(sock, ec);

    if (ec) {
        throw std::system_error(ec, "accept failed");
    }

    return std::make_shared<connection>(std::move(sock));
}

} // namespace net
} // namespace mini_http

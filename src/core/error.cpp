/**
 * @file error.cpp
 * @brief Error category singleton implementations
 */

#include "mini_http/core/error_category.hpp"

namespace mini_http {
namespace error {

namespace detail {

// Static instances of error categories
// Using function-local static for thread-safe initialization

static const protocol_category_impl& get_protocol_category_instance() {
    static const protocol_category_impl instance;
    return instance;
}

static const network_category_impl& get_network_category_instance() {
    static const network_category_impl instance;
    return instance;
}

static const file_category_impl& get_file_category_instance() {
    static const file_category_impl instance;
    return instance;
}

static const general_category_impl& get_general_category_instance() {
    static const general_category_impl instance;
    return instance;
}

} // namespace detail

const std::error_category& protocol_category() noexcept {
    return detail::get_protocol_category_instance();
}

const std::error_category& network_category() noexcept {
    return detail::get_network_category_instance();
}

const std::error_category& file_category() noexcept {
    return detail::get_file_category_instance();
}

const std::error_category& general_category() noexcept {
    return detail::get_general_category_instance();
}

} // namespace error
} // namespace mini_http

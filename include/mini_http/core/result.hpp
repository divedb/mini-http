/**
 * @file result.hpp
 * @brief Result type for mini_http
 *
 * This file provides a result type that can hold either a value or an error.
 * It uses std::expected if available (C++23), otherwise provides a fallback.
 */

#ifndef MINI_HTTP_CORE_RESULT_HPP
#define MINI_HTTP_CORE_RESULT_HPP

#include "error.hpp"

#include <system_error>
#include <type_traits>
#include <utility>
#include <variant>

// Check for std::expected support
#if defined(__cpp_lib_expected) && __cpp_lib_expected >= 202211L
    #include <expected>
    #define MINI_HTTP_HAS_EXPECTED 1
#else
    #define MINI_HTTP_HAS_EXPECTED 0
#endif

namespace mini_http {

#if MINI_HTTP_HAS_EXPECTED

// Use std::expected if available
template<typename T, typename E = std::error_code>
using result = std::expected<T, E>;

template<typename E = std::error_code>
using unexpected = std::unexpected<E>;

template<typename E>
auto make_unexpected(E&& e) {
    return std::unexpected(std::forward<E>(e));
}

#else

/**
 * @brief A type representing an unexpected error
 *
 * @tparam E Error type (default: std::error_code)
 */
template<typename E = std::error_code>
class unexpected {
public:
    /// Construct from an error
    explicit unexpected(E e) : error_(std::move(e)) {}

    /// Get the error
    [[nodiscard]] const E& error() const& noexcept { return error_; }
    [[nodiscard]] E&& error() && noexcept { return std::move(error_); }

private:
    E error_;
};

// Deduction guide
template<typename E>
unexpected(E) -> unexpected<E>;

/**
 * @brief Helper to create an unexpected
 */
template<typename E>
auto make_unexpected(E&& e) {
    return unexpected<std::decay_t<E>>(std::forward<E>(e));
}

/**
 * @brief A result type that holds either a value or an error
 *
 * This is a simplified implementation of std::expected for C++20.
 * It provides the essential functionality needed for error handling.
 *
 * @tparam T Value type
 * @tparam E Error type (default: std::error_code)
 */
template<typename T, typename E = std::error_code>
class result {
public:
    /// The value type
    using value_type = T;

    /// The error type
    using error_type = E;

    /// Construct with a value
    template<typename U = T, typename = std::enable_if_t<!std::is_same_v<std::decay_t<U>, result>>>
    result(U&& value) : data_(std::in_place_index<0>, std::forward<U>(value)) {}  // NOLINT

    /// Construct with an unexpected error
    result(unexpected<E> u) : data_(std::in_place_index<1>, std::move(u).error()) {}  // NOLINT

    /// Check if this holds a value
    [[nodiscard]] bool has_value() const noexcept {
        return data_.index() == 0;
    }

    /// Boolean conversion
    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }

    /// Get the value (must have a value)
    [[nodiscard]] T& value() & {
        check_has_value();
        return std::get<0>(data_);
    }

    [[nodiscard]] const T& value() const& {
        check_has_value();
        return std::get<0>(data_);
    }

    [[nodiscard]] T&& value() && {
        check_has_value();
        return std::get<0>(std::move(data_));
    }

    [[nodiscard]] const T&& value() const&& {
        check_has_value();
        return std::get<0>(std::move(data_));
    }

    /// Dereference operator
    [[nodiscard]] T& operator*() & noexcept {
        return std::get<0>(data_);
    }

    [[nodiscard]] const T& operator*() const& noexcept {
        return std::get<0>(data_);
    }

    [[nodiscard]] T&& operator*() && noexcept {
        return std::get<0>(std::move(data_));
    }

    /// Arrow operator
    [[nodiscard]] T* operator->() noexcept {
        return &std::get<0>(data_);
    }

    [[nodiscard]] const T* operator->() const noexcept {
        return &std::get<0>(data_);
    }

    /// Get the error (must have an error)
    [[nodiscard]] E& error() & {
        check_has_error();
        return std::get<1>(data_);
    }

    [[nodiscard]] const E& error() const& {
        check_has_error();
        return std::get<1>(data_);
    }

    [[nodiscard]] E&& error() && {
        check_has_error();
        return std::get<1>(std::move(data_));
    }

    /// Get value or a default
    template<typename U>
    [[nodiscard]] T value_or(U&& default_value) const& {
        return has_value() ? **this : static_cast<T>(std::forward<U>(default_value));
    }

    template<typename U>
    [[nodiscard]] T value_or(U&& default_value) && {
        return has_value() ? std::move(**this) : static_cast<T>(std::forward<U>(default_value));
    }

    /// Transform the value
    template<typename F>
    [[nodiscard]] auto transform(F&& f) const& -> result<std::invoke_result_t<F, const T&>, E> {
        if (has_value()) {
            return std::invoke(std::forward<F>(f), **this);
        }
        return make_unexpected(error());
    }

    template<typename F>
    [[nodiscard]] auto transform(F&& f) && -> result<std::invoke_result_t<F, T&&>, E> {
        if (has_value()) {
            return std::invoke(std::forward<F>(f), std::move(**this));
        }
        return make_unexpected(std::move(*this).error());
    }

    /// And_then (flat map)
    template<typename F>
    [[nodiscard]] auto and_then(F&& f) const& -> std::invoke_result_t<F, const T&> {
        if (has_value()) {
            return std::invoke(std::forward<F>(f), **this);
        }
        return make_unexpected(error());
    }

    template<typename F>
    [[nodiscard]] auto and_then(F&& f) && -> std::invoke_result_t<F, T&&> {
        if (has_value()) {
            return std::invoke(std::forward<F>(f), std::move(**this));
        }
        return make_unexpected(std::move(*this).error());
    }

private:
    void check_has_value() const {
        if (!has_value()) {
            // In a real implementation, we might throw bad_expected_access
            // For now, just terminate
            std::terminate();
        }
    }

    void check_has_error() const {
        if (has_value()) {
            std::terminate();
        }
    }

    std::variant<T, E> data_;
};

// Specialization for void value type
template<typename E>
class result<void, E> {
public:
    using value_type = void;
    using error_type = E;

    /// Construct with success
    result() : data_(std::monostate{}) {}

    /// Construct with an unexpected error
    result(unexpected<E> u) : data_(std::move(u).error()) {}  // NOLINT

    /// Check if this holds a value (success)
    [[nodiscard]] bool has_value() const noexcept {
        return std::holds_alternative<std::monostate>(data_);
    }

    /// Boolean conversion
    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }

    /// Get the error (must have an error)
    [[nodiscard]] E& error() & {
        check_has_error();
        return std::get<E>(data_);
    }

    [[nodiscard]] const E& error() const& {
        check_has_error();
        return std::get<E>(data_);
    }

    [[nodiscard]] E&& error() && {
        check_has_error();
        return std::get<E>(std::move(data_));
    }

private:
    void check_has_error() const {
        if (has_value()) {
            std::terminate();
        }
    }

    std::variant<std::monostate, E> data_;
};

#endif // MINI_HTTP_HAS_EXPECTED

// ============================================================================
// Convenience aliases using mini_http::error::code
// ============================================================================

/// Result type with mini_http error code
template<typename T>
using Result = result<T, std::error_code>;

/// Void result type
using VoidResult = result<void, std::error_code>;

// ============================================================================
// Convenience functions
// ============================================================================

/**
 * @brief Create a successful result
 */
template<typename T>
Result<T> ok(T&& value) {
    return Result<T>(std::forward<T>(value));
}

/**
 * @brief Create a successful void result
 */
inline VoidResult ok() {
    return VoidResult();
}

/**
 * @brief Create a failed result
 */
template<typename T>
Result<T> fail(error::code e) {
    return Result<T>(make_unexpected(make_error_code(e)));
}

/**
 * @brief Create a failed void result
 */
inline VoidResult fail(error::code e) {
    return VoidResult(make_unexpected(make_error_code(e)));
}

} // namespace mini_http

#endif // MINI_HTTP_CORE_RESULT_HPP

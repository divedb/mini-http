/**
 * @file fields.hpp
 * @brief HTTP header fields container
 *
 * This file provides a container for HTTP header fields with case-insensitive
 * lookup, inspired by Boost.Beast's fields class.
 */

#ifndef MINI_HTTP_HTTP_FIELDS_HPP
#define MINI_HTTP_HTTP_FIELDS_HPP

#include "field.hpp"

#include "../core/string.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mini_http {
namespace http {

/**
 * @brief A single header field (name-value pair)
 */
struct field_entry {
    /// Field name (stored as-is from input)
    std::string name;

    /// Field value
    std::string value;

    field_entry() = default;

    field_entry(std::string n, std::string v)
        : name(std::move(n)), value(std::move(v)) {}

    field_entry(std::string_view n, std::string_view v)
        : name(n), value(v) {}
};

/**
 * @brief Container for HTTP header fields
 *
 * Provides case-insensitive lookup while preserving original case.
 * Supports multiple values for the same field name.
 */
class fields {
public:
    /// Entry type
    using value_type = field_entry;

    /// Iterator type
    using iterator = std::vector<field_entry>::iterator;

    /// Const iterator type
    using const_iterator = std::vector<field_entry>::const_iterator;

    /// Size type
    using size_type = std::size_t;

    /// Default constructor
    fields() = default;

    /// Construct with reserved capacity
    explicit fields(size_type reserve_count) {
        entries_.reserve(reserve_count);
    }

    // =========================================================================
    // Element access
    // =========================================================================

    /**
     * @brief Get the first value for a field (case-insensitive)
     *
     * @param name Field name
     * @return First value, or empty optional if not found
     */
    [[nodiscard]] std::optional<std::string_view> get(std::string_view name) const noexcept {
        for (const auto& entry : entries_) {
            if (string::iequals(entry.name, name)) {
                return entry.value;
            }
        }
        return std::nullopt;
    }

    /**
     * @brief Get the first value for a standard field
     *
     * @param f Standard field
     * @return First value, or empty optional if not found
     */
    [[nodiscard]] std::optional<std::string_view> get(field f) const noexcept {
        return get(to_string(f));
    }

    /**
     * @brief Get all values for a field (case-insensitive)
     *
     * @param name Field name
     * @return Vector of values
     */
    [[nodiscard]] std::vector<std::string_view> get_all(std::string_view name) const {
        std::vector<std::string_view> result;
        for (const auto& entry : entries_) {
            if (string::iequals(entry.name, name)) {
                result.push_back(entry.value);
            }
        }
        return result;
    }

    /**
     * @brief Get all values for a standard field
     *
     * @param f Standard field
     * @return Vector of values
     */
    [[nodiscard]] std::vector<std::string_view> get_all(field f) const {
        return get_all(to_string(f));
    }

    /**
     * @brief Array access operator (case-insensitive)
     *
     * Returns the first value or empty string if not found.
     *
     * @param name Field name
     * @return First value or empty string
     */
    [[nodiscard]] std::string_view operator[](std::string_view name) const noexcept {
        auto v = get(name);
        return v.value_or(std::string_view{});
    }

    /**
     * @brief Array access operator for standard field
     *
     * @param f Standard field
     * @return First value or empty string
     */
    [[nodiscard]] std::string_view operator[](field f) const noexcept {
        return (*this)[to_string(f)];
    }

    // =========================================================================
    // Modifiers
    // =========================================================================

    /**
     * @brief Set a field value (replaces all existing values)
     *
     * @param name Field name
     * @param value Field value
     */
    void set(std::string_view name, std::string_view value) {
        // Remove all existing entries with this name
        erase(name);
        // Add new entry
        entries_.emplace_back(name, value);
    }

    /**
     * @brief Set a standard field value
     *
     * @param f Standard field
     * @param value Field value
     */
    void set(field f, std::string_view value) {
        set(to_string(f), value);
    }

    /**
     * @brief Append a field value (keeps existing values)
     *
     * @param name Field name
     * @param value Field value
     */
    void append(std::string_view name, std::string_view value) {
        entries_.emplace_back(name, value);
    }

    /**
     * @brief Append a standard field value
     *
     * @param f Standard field
     * @param value Field value
     */
    void append(field f, std::string_view value) {
        append(to_string(f), value);
    }

    /**
     * @brief Erase all entries with the given name
     *
     * @param name Field name (case-insensitive)
     * @return Number of entries erased
     */
    size_type erase(std::string_view name) {
        auto old_size = entries_.size();
        entries_.erase(
            std::remove_if(entries_.begin(), entries_.end(),
                [&name](const field_entry& e) {
                    return string::iequals(e.name, name);
                }),
            entries_.end()
        );
        return old_size - entries_.size();
    }

    /**
     * @brief Erase all entries with the given standard field
     *
     * @param f Standard field
     * @return Number of entries erased
     */
    size_type erase(field f) {
        return erase(to_string(f));
    }

    /**
     * @brief Clear all fields
     */
    void clear() noexcept {
        entries_.clear();
    }

    // =========================================================================
    // Capacity
    // =========================================================================

    /**
     * @brief Check if empty
     */
    [[nodiscard]] bool empty() const noexcept {
        return entries_.empty();
    }

    /**
     * @brief Get number of fields
     */
    [[nodiscard]] size_type size() const noexcept {
        return entries_.size();
    }

    /**
     * @brief Reserve capacity
     */
    void reserve(size_type n) {
        entries_.reserve(n);
    }

    // =========================================================================
    // Iteration
    // =========================================================================

    [[nodiscard]] iterator begin() noexcept { return entries_.begin(); }
    [[nodiscard]] iterator end() noexcept { return entries_.end(); }
    [[nodiscard]] const_iterator begin() const noexcept { return entries_.begin(); }
    [[nodiscard]] const_iterator end() const noexcept { return entries_.end(); }
    [[nodiscard]] const_iterator cbegin() const noexcept { return entries_.cbegin(); }
    [[nodiscard]] const_iterator cend() const noexcept { return entries_.cend(); }

    // =========================================================================
    // Lookup
    // =========================================================================

    /**
     * @brief Count fields with the given name
     *
     * @param name Field name (case-insensitive)
     * @return Number of matching fields
     */
    [[nodiscard]] size_type count(std::string_view name) const noexcept {
        return static_cast<size_type>(std::count_if(
            entries_.begin(), entries_.end(),
            [&name](const field_entry& e) {
                return string::iequals(e.name, name);
            }
        ));
    }

    /**
     * @brief Count fields with the given standard field
     *
     * @param f Standard field
     * @return Number of matching fields
     */
    [[nodiscard]] size_type count(field f) const noexcept {
        return count(to_string(f));
    }

    /**
     * @brief Check if a field exists
     *
     * @param name Field name (case-insensitive)
     * @return true if at least one field exists
     */
    [[nodiscard]] bool contains(std::string_view name) const noexcept {
        return count(name) > 0;
    }

    /**
     * @brief Check if a standard field exists
     *
     * @param f Standard field
     * @return true if at least one field exists
     */
    [[nodiscard]] bool contains(field f) const noexcept {
        return contains(to_string(f));
    }

    // =========================================================================
    // Convenience methods for common fields
    // =========================================================================

    /**
     * @brief Get Content-Length value
     *
     * @return Content-Length as integer, or 0 if not present or invalid
     */
    [[nodiscard]] std::size_t content_length() const noexcept {
        auto v = get(field::content_length);
        if (!v) return 0;
        try {
            return std::stoul(std::string(*v));
        } catch (...) {
            return 0;
        }
    }

    /**
     * @brief Set Content-Length value
     *
     * @param len Content length
     */
    void content_length(std::size_t len) {
        set(field::content_length, std::to_string(len));
    }

    /**
     * @brief Get Content-Type value
     *
     * @return Content-Type string, or empty if not present
     */
    [[nodiscard]] std::string_view content_type() const noexcept {
        return (*this)[field::content_type];
    }

    /**
     * @brief Set Content-Type value
     *
     * @param type Content type string
     */
    void content_type(std::string_view type) {
        set(field::content_type, type);
    }

    /**
     * @brief Get Host value
     *
     * @return Host string, or empty if not present
     */
    [[nodiscard]] std::string_view host() const noexcept {
        return (*this)[field::host];
    }

    /**
     * @brief Set Host value
     *
     * @param h Host string
     */
    void host(std::string_view h) {
        set(field::host, h);
    }

    /**
     * @brief Check if connection should be kept alive
     *
     * For HTTP/1.0, keep-alive requires "Connection: keep-alive" header.
     *
     * @return true if keep-alive is requested
     */
    [[nodiscard]] bool keep_alive() const noexcept {
        auto conn = get(field::connection);
        if (!conn) return false;
        auto trimmed = string::trim(*conn);
        return string::iequals(trimmed, "keep-alive");
    }

    /**
     * @brief Set Connection header for keep-alive
     *
     * @param keep_alive Whether to keep connection alive
     */
    void keep_alive(bool keep_alive) {
        if (keep_alive) {
            set(field::connection, "keep-alive");
        } else {
            set(field::connection, "close");
        }
    }

private:
    std::vector<field_entry> entries_;
};

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_FIELDS_HPP

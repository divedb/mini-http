/**
 * @file date.hpp
 * @brief HTTP date parsing and generation (RFC 1123 / RFC 1945 Section 3.3)
 *
 * RFC 1945 Section 3.3 requires support for three date formats:
 * 1. RFC 1123: Sun, 06 Nov 1994 08:49:37 GMT (preferred)
 * 2. RFC 850:  Sunday, 06-Nov-94 08:49:37 GMT (obsolete)
 * 3. ANSI C:   Sun Nov  6 08:49:37 1994
 *
 * All dates MUST be in GMT/UTC timezone.
 */

#ifndef MINI_HTTP_HTTP_DATE_HPP
#define MINI_HTTP_HTTP_DATE_HPP

#include "../core/result.hpp"

#include <chrono>
#include <optional>
#include <string>
#include <string_view>

namespace mini_http {
namespace http {

// ============================================================================
// Date Type Aliases
// ============================================================================

/// HTTP timestamp type (seconds since Unix epoch)
using http_time = std::chrono::system_clock::time_point;

/// Duration types
using http_seconds = std::chrono::seconds;
using http_minutes = std::chrono::minutes;
using http_hours = std::chrono::hours;
using http_days = std::chrono::duration<int, std::ratio<86400>>;

// ============================================================================
// Date Parsing
// ============================================================================

/**
 * @brief Parse an HTTP date string
 *
 * Supports all three RFC 1945 date formats:
 * - RFC 1123: "Sun, 06 Nov 1994 08:49:37 GMT"
 * - RFC 850:  "Sunday, 06-Nov-94 08:49:37 GMT"
 * - ANSI C:   "Sun Nov  6 08:49:37 1994"
 *
 * @param date_str Date string to parse
 * @return Parsed time_point, or error if invalid
 */
[[nodiscard]] Result<http_time> parse_http_date(std::string_view date_str);

/**
 * @brief Parse an HTTP date string (throws on error)
 *
 * @param date_str Date string to parse
 * @return Parsed time_point
 * @throws std::runtime_error if parsing fails
 */
[[nodiscard]] http_time parse_http_date_throw(std::string_view date_str);

/**
 * @brief Try to parse a date string, returning nullopt on failure
 *
 * @param date_str Date string to parse
 * @return Parsed time_point, or nullopt if invalid
 */
[[nodiscard]] std::optional<http_time> try_parse_http_date(std::string_view date_str) noexcept;

// ============================================================================
// Date Generation
// ============================================================================

/**
 * @brief Format a time_point as RFC 1123 date string
 *
 * Output format: "Sun, 06 Nov 1994 08:49:37 GMT"
 *
 * @param time Time point to format
 * @return RFC 1123 formatted date string
 */
[[nodiscard]] std::string format_http_date(http_time time);

/**
 * @brief Get the current time as an RFC 1123 date string
 *
 * @return Current time in RFC 1123 format
 */
[[nodiscard]] std::string format_http_date_now();

// ============================================================================
// Date Utilities
// ============================================================================

/**
 * @brief Convert time_t to http_time
 */
[[nodiscard]] http_time to_http_time(std::time_t t) noexcept;

/**
 * @brief Convert http_time to time_t
 */
[[nodiscard]] std::time_t to_time_t(http_time time) noexcept;

/**
 * @brief Get current HTTP time
 */
[[nodiscard]] http_time http_time_now() noexcept;

/**
 * @brief Create an HTTP time from components
 *
 * @param year Year (e.g., 1994)
 * @param month Month (1-12)
 * @param day Day (1-31)
 * @param hour Hour (0-23)
 * @param minute Minute (0-59)
 * @param second Second (0-59)
 * @return Time point in UTC
 */
[[nodiscard]] http_time make_http_time(
    int year, int month, int day,
    int hour = 0, int minute = 0, int second = 0
);

/**
 * @brief Check if a time is in the past
 *
 * @param time Time to check
 * @return true if time is before now
 */
[[nodiscard]] bool is_expired(http_time time) noexcept;

/**
 * @brief Check if a time is in the past relative to a reference time
 *
 * @param time Time to check
 * @param reference Reference time
 * @return true if time is before reference
 */
[[nodiscard]] bool is_expired(http_time time, http_time reference) noexcept;

/**
 * @brief Calculate seconds until a given time
 *
 * @param time Target time
 * @return Seconds until time (negative if already passed)
 */
[[nodiscard]] http_seconds seconds_until(http_time time) noexcept;

/**
 * @brief Calculate age of a resource (time since last modified)
 *
 * @param last_modified Last modification time
 * @return Age in seconds
 */
[[nodiscard]] http_seconds calculate_age(http_time last_modified) noexcept;

/**
 * @brief Calculate age of a resource relative to a reference time
 *
 * @param last_modified Last modification time
 * @param reference Reference time (e.g., current time)
 * @return Age in seconds
 */
[[nodiscard]] http_seconds calculate_age(http_time last_modified, http_time reference) noexcept;

// ============================================================================
// Date Validation
// ============================================================================

/**
 * @brief Check if a string looks like a valid HTTP date
 *
 * @param date_str String to check
 * @return true if the string appears to be a valid date format
 */
[[nodiscard]] bool is_http_date(std::string_view date_str) noexcept;

/**
 * @brief Validate date components
 *
 * @param year Year
 * @param month Month (1-12)
 * @param day Day (1-31)
 * @param hour Hour (0-23)
 * @param minute Minute (0-59)
 * @param second Second (0-59)
 * @return true if all components are in valid ranges
 */
[[nodiscard]] bool is_valid_date(
    int year, int month, int day,
    int hour, int minute, int second
) noexcept;

// ============================================================================
// Month and Weekday Names
// ============================================================================

namespace detail {

/// Full month names (January, February, ...)
[[nodiscard]] const char* month_name(int month) noexcept;

/// Abbreviated month names (Jan, Feb, ...)
[[nodiscard]] const char* month_abbr(int month) noexcept;

/// Full weekday names (Sunday, Monday, ...)
[[nodiscard]] const char* weekday_name(int weekday) noexcept;

/// Abbreviated weekday names (Sun, Mon, ...)
[[nodiscard]] const char* weekday_abbr(int weekday) noexcept;

/// Parse month name (full or abbreviated)
[[nodiscard]] std::optional<int> parse_month(std::string_view name) noexcept;

/// Parse weekday name (full or abbreviated)
[[nodiscard]] std::optional<int> parse_weekday(std::string_view name) noexcept;

} // namespace detail

} // namespace http
} // namespace mini_http

#endif // MINI_HTTP_HTTP_DATE_HPP

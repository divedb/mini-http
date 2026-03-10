/**
 * @file date.cpp
 * @brief HTTP date parsing and generation implementation (RFC 1123)
 */

#include "mini_http/http/date.hpp"
#include "mini_http/core/string.hpp"

#include <array>
#include <cctype>
#include <ctime>

namespace mini_http {
namespace http {

// ============================================================================
// Internal Utilities
// ============================================================================

namespace detail {

// Month names
static constexpr std::array<const char*, 12> month_names = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

static constexpr std::array<const char*, 12> month_abbrs = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

// Weekday names (Sunday = 0)
static constexpr std::array<const char*, 7> weekday_names = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};

static constexpr std::array<const char*, 7> weekday_abbrs = {
    "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};

const char* month_name(int month) noexcept {
    if (month >= 1 && month <= 12) {
        return month_names[static_cast<std::size_t>(month - 1)];
    }
    return "";
}

const char* month_abbr(int month) noexcept {
    if (month >= 1 && month <= 12) {
        return month_abbrs[static_cast<std::size_t>(month - 1)];
    }
    return "";
}

const char* weekday_name(int weekday) noexcept {
    if (weekday >= 0 && weekday <= 6) {
        return weekday_names[static_cast<std::size_t>(weekday)];
    }
    return "";
}

const char* weekday_abbr(int weekday) noexcept {
    if (weekday >= 0 && weekday <= 6) {
        return weekday_abbrs[static_cast<std::size_t>(weekday)];
    }
    return "";
}

std::optional<int> parse_month(std::string_view name) noexcept {
    if (name.empty()) {
        return std::nullopt;
    }

    // Check abbreviated names (case-insensitive)
    for (std::size_t i = 0; i < month_abbrs.size(); ++i) {
        if (string::iequals(name, month_abbrs[i])) {
            return static_cast<int>(i + 1);
        }
    }

    // Check full names (case-insensitive)
    for (std::size_t i = 0; i < month_names.size(); ++i) {
        if (string::iequals(name, month_names[i])) {
            return static_cast<int>(i + 1);
        }
    }

    return std::nullopt;
}

std::optional<int> parse_weekday(std::string_view name) noexcept {
    if (name.empty()) {
        return std::nullopt;
    }

    // Check abbreviated names (case-insensitive)
    for (std::size_t i = 0; i < weekday_abbrs.size(); ++i) {
        if (string::iequals(name, weekday_abbrs[i])) {
            return static_cast<int>(i);
        }
    }

    // Check full names (case-insensitive)
    for (std::size_t i = 0; i < weekday_names.size(); ++i) {
        if (string::iequals(name, weekday_names[i])) {
            return static_cast<int>(i);
        }
    }

    return std::nullopt;
}

// Skip whitespace
std::string_view skip_whitespace(std::string_view s) noexcept {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) {
        s.remove_prefix(1);
    }
    return s;
}

// Parse integer from string view
std::optional<int> parse_int(std::string_view& s, std::size_t max_digits = 4) noexcept {
    if (s.empty()) {
        return std::nullopt;
    }

    int result = 0;
    std::size_t count = 0;

    while (!s.empty() && count < max_digits) {
        char c = s.front();
        if (c >= '0' && c <= '9') {
            result = result * 10 + (c - '0');
            s.remove_prefix(1);
            ++count;
        } else {
            break;
        }
    }

    if (count == 0) {
        return std::nullopt;
    }

    return result;
}

// Parse a token (sequence of non-delimiter characters)
std::string_view parse_token(std::string_view& s, const char* delims = " \t,-:") noexcept {
    std::size_t start = 0;
    while (start < s.size() && std::strchr(delims, s[start]) == nullptr) {
        ++start;
    }

    std::string_view token = s.substr(0, start);
    s.remove_prefix(start);
    return token;
}

// Skip delimiter characters
void skip_delim(std::string_view& s, const char* delims = " \t,-:") noexcept {
    while (!s.empty() && std::strchr(delims, s.front()) != nullptr) {
        s.remove_prefix(1);
    }
}

} // namespace detail

// ============================================================================
// Date Parsing
// ============================================================================

Result<http_time> parse_http_date(std::string_view date_str) {
    auto result = try_parse_http_date(date_str);
    if (result) {
        return *result;
    }
    return fail<http_time>(error::code::bad_header_value);
}

http_time parse_http_date_throw(std::string_view date_str) {
    auto result = parse_http_date(date_str);
    if (!result) {
        throw std::runtime_error("HTTP date parse failed: " + result.error().message());
    }
    return *result;
}

std::optional<http_time> try_parse_http_date(std::string_view date_str) noexcept {
    using namespace detail;

    // Trim leading/trailing whitespace
    date_str = string::trim(date_str);
    if (date_str.empty()) {
        return std::nullopt;
    }

    int year = 0, month = 0, day = 0;
    int hour = 0, minute = 0, second = 0;

    std::string_view s = date_str;

    // Detect format by looking at the first token
    std::string_view first_token = parse_token(s, " \t,");
    // Only skip spaces and tabs, NOT comma (we need to check for it)
    skip_delim(s, " \t");

    // Check if first token is a weekday name
    auto wd = parse_weekday(first_token);
    if (wd.has_value()) {
        // Weekday is parsed but not used for time calculation
        // (it's only for validation/display purposes)

        // RFC 1123 format: "Sun, 06 Nov 1994 08:49:37 GMT"
        // or RFC 850 format: "Sunday, 06-Nov-94 08:49:37 GMT"
        // or ANSI C format: "Sun Nov  6 08:49:37 1994"

        // Check what comes after weekday
        if (!s.empty() && s.front() == ',') {
            // RFC 1123 or RFC 850 format
            s.remove_prefix(1);
            s = skip_whitespace(s);

            // Parse day
            auto d = parse_int(s, 2);
            if (!d) return std::nullopt;
            day = *d;

            skip_delim(s, " \t-");

            // Parse month
            std::string_view month_token = parse_token(s, " \t-");
            auto m = parse_month(month_token);
            if (!m) return std::nullopt;
            month = *m;

            skip_delim(s, " \t-");

            // Parse year (could be 2 or 4 digits)
            auto y = parse_int(s, 4);
            if (!y) return std::nullopt;
            year = *y;
            if (year < 100) {
                // RFC 850 uses 2-digit years
                // RFC 1945 says: years 00-99 should be interpreted as 1900-1999
                // But modern practice interprets as current century
                // We'll use the more common interpretation:
                if (year >= 70) {
                    year += 1900;
                } else {
                    year += 2000;
                }
            }

            skip_delim(s, " \t");

            // Parse time HH:MM:SS
            auto h = parse_int(s, 2);
            if (!h) return std::nullopt;
            hour = *h;

            skip_delim(s, ":");

            auto min = parse_int(s, 2);
            if (!min) return std::nullopt;
            minute = *min;

            skip_delim(s, ":");

            auto sec = parse_int(s, 2);
            if (!sec) return std::nullopt;
            second = *sec;

            skip_delim(s, " \t");

            // Parse "GMT" (should be present but we're lenient)
            // std::string_view zone = parse_token(s, " \t");
            // We ignore the timezone - HTTP dates must be GMT
        } else {
            // ANSI C asctime format: "Sun Nov  6 08:49:37 1994"
            // weekday already parsed, now parse month
            std::string_view month_token = parse_token(s, " \t");
            auto m = parse_month(month_token);
            if (!m) return std::nullopt;
            month = *m;

            s = skip_whitespace(s);

            // Parse day (may have leading space for single digits)
            auto d = parse_int(s, 2);
            if (!d) return std::nullopt;
            day = *d;

            s = skip_whitespace(s);

            // Parse time HH:MM:SS
            auto h = parse_int(s, 2);
            if (!h) return std::nullopt;
            hour = *h;

            skip_delim(s, ":");

            auto min = parse_int(s, 2);
            if (!min) return std::nullopt;
            minute = *min;

            skip_delim(s, ":");

            auto sec = parse_int(s, 2);
            if (!sec) return std::nullopt;
            second = *sec;

            s = skip_whitespace(s);

            // Parse year
            auto y = parse_int(s, 4);
            if (!y) return std::nullopt;
            year = *y;
        }
    } else {
        // First token is not a weekday - could be day number
        // Try parsing as day first (some non-standard formats)

        auto d = parse_int(s, 2);
        if (!d) return std::nullopt;
        day = *d;

        skip_delim(s, " \t-");

        // Parse month
        std::string_view month_token = parse_token(s, " \t-");
        auto m = parse_month(month_token);
        if (!m) return std::nullopt;
        month = *m;

        skip_delim(s, " \t-");

        // Parse year
        auto y = parse_int(s, 4);
        if (!y) return std::nullopt;
        year = *y;

        skip_delim(s, " \t");

        // Parse time
        auto h = parse_int(s, 2);
        if (!h) return std::nullopt;
        hour = *h;

        skip_delim(s, ":");

        auto min = parse_int(s, 2);
        if (!min) return std::nullopt;
        minute = *min;

        skip_delim(s, ":");

        auto sec = parse_int(s, 2);
        if (!sec) return std::nullopt;
        second = *sec;
    }

    // Validate the parsed values
    if (!is_valid_date(year, month, day, hour, minute, second)) {
        return std::nullopt;
    }

    // Create time_point
    return make_http_time(year, month, day, hour, minute, second);
}

// ============================================================================
// Date Generation
// ============================================================================

std::string format_http_date(http_time time) {
    std::time_t tt = to_time_t(time);
    std::tm* tm = std::gmtime(&tt);

    if (!tm) {
        return {};
    }

    // Format: "Sun, 06 Nov 1994 08:49:37 GMT"
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer),
        "%s, %02d %s %04d %02d:%02d:%02d GMT",
        detail::weekday_abbr(tm->tm_wday),
        tm->tm_mday,
        detail::month_abbr(tm->tm_mon + 1),
        tm->tm_year + 1900,
        tm->tm_hour,
        tm->tm_min,
        tm->tm_sec
    );

    return std::string(buffer);
}

std::string format_http_date_now() {
    return format_http_date(http_time_now());
}

// ============================================================================
// Date Utilities
// ============================================================================

http_time to_http_time(std::time_t t) noexcept {
    return std::chrono::system_clock::from_time_t(t);
}

std::time_t to_time_t(http_time time) noexcept {
    return std::chrono::system_clock::to_time_t(time);
}

http_time http_time_now() noexcept {
    return std::chrono::system_clock::now();
}

http_time make_http_time(int year, int month, int day, int hour, int minute, int second) {
    std::tm tm = {};
    tm.tm_year = year - 1900;
    tm.tm_mon = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = second;
    tm.tm_isdst = 0;  // UTC, no DST

    // Use timegm if available (POSIX), otherwise use portable method
#ifdef _WIN32
    std::time_t tt = _mkgmtime(&tm);
#else
    std::time_t tt = timegm(&tm);
#endif

    return to_http_time(tt);
}

bool is_expired(http_time time) noexcept {
    return is_expired(time, http_time_now());
}

bool is_expired(http_time time, http_time reference) noexcept {
    return time < reference;
}

http_seconds seconds_until(http_time time) noexcept {
    auto now = http_time_now();
    return std::chrono::duration_cast<http_seconds>(time - now);
}

http_seconds calculate_age(http_time last_modified) noexcept {
    return calculate_age(last_modified, http_time_now());
}

http_seconds calculate_age(http_time last_modified, http_time reference) noexcept {
    return std::chrono::duration_cast<http_seconds>(reference - last_modified);
}

// ============================================================================
// Date Validation
// ============================================================================

bool is_http_date(std::string_view date_str) noexcept {
    return try_parse_http_date(date_str).has_value();
}

bool is_valid_date(int year, int month, int day, int hour, int minute, int second) noexcept {
    // Basic range checks
    if (year < 1970 || year > 9999) return false;
    if (month < 1 || month > 12) return false;
    if (day < 1 || day > 31) return false;
    if (hour < 0 || hour > 23) return false;
    if (minute < 0 || minute > 59) return false;
    if (second < 0 || second > 59) return false;

    // Days per month (non-leap year)
    static constexpr int days_in_month[] = {
        0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };

    int max_day = days_in_month[month];

    // Leap year check for February
    if (month == 2) {
        bool is_leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        if (is_leap) {
            max_day = 29;
        }
    }

    if (day > max_day) {
        return false;
    }

    return true;
}

} // namespace http
} // namespace mini_http

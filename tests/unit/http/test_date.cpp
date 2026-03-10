/**
 * @file test_date.cpp
 * @brief Unit tests for HTTP date parsing and generation
 */

#include <mini_http/http/date.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// RFC 1123 Format Tests
// ============================================================================

TEST(HTTPDateTest, ParseRFC1123) {
    // Standard RFC 1123 format
    auto result = parse_http_date("Sun, 06 Nov 1994 08:49:37 GMT");
    ASSERT_TRUE(result.has_value());

    // Verify the time can be converted back
    std::string formatted = format_http_date(*result);
    EXPECT_EQ(formatted, "Sun, 06 Nov 1994 08:49:37 GMT");
}

TEST(HTTPDateTest, ParseRFC1123VariousDates) {
    struct TestCase {
        std::string input;
        int expected_year;
        int expected_month;
        int expected_day;
        int expected_hour;
        int expected_minute;
        int expected_second;
    };

    std::vector<TestCase> cases = {
        {"Mon, 01 Jan 2024 00:00:00 GMT", 2024, 1, 1, 0, 0, 0},
        {"Tue, 29 Feb 2024 12:30:45 GMT", 2024, 2, 29, 12, 30, 45},  // Leap year
        {"Wed, 31 Dec 1999 23:59:59 GMT", 1999, 12, 31, 23, 59, 59},
        {"Thu, 15 Jun 2023 10:20:30 GMT", 2023, 6, 15, 10, 20, 30},
        {"Fri, 01 Jan 1970 00:00:00 GMT", 1970, 1, 1, 0, 0, 0},  // Unix epoch
    };

    for (const auto& tc : cases) {
        auto result = parse_http_date(tc.input);
        ASSERT_TRUE(result.has_value()) << "Failed to parse: " << tc.input;

        auto expected = make_http_time(tc.expected_year, tc.expected_month, tc.expected_day,
                                        tc.expected_hour, tc.expected_minute, tc.expected_second);
        EXPECT_EQ(*result, expected) << "Mismatch for: " << tc.input;
    }
}

TEST(HTTPDateTest, ParseRFC1123CaseInsensitive) {
    // RFC 1123 with lowercase weekday/month
    auto result1 = parse_http_date("sun, 06 nov 1994 08:49:37 GMT");
    EXPECT_TRUE(result1.has_value());

    // Mixed case
    auto result2 = parse_http_date("SUN, 06 NOV 1994 08:49:37 GMT");
    EXPECT_TRUE(result2.has_value());
}

// ============================================================================
// RFC 850 Format Tests
// ============================================================================

TEST(HTTPDateTest, ParseRFC850) {
    // RFC 850 format (obsolete but must be supported)
    auto result = parse_http_date("Sunday, 06-Nov-94 08:49:37 GMT");
    ASSERT_TRUE(result.has_value());

    // 2-digit year 94 should be 1994
    std::string formatted = format_http_date(*result);
    EXPECT_EQ(formatted, "Sun, 06 Nov 1994 08:49:37 GMT");
}

TEST(HTTPDateTest, ParseRFC850YearInterpretation) {
    // 2-digit years: 70-99 -> 1970-1999, 00-69 -> 2000-2069
    auto r1 = parse_http_date("Friday, 01-Jan-70 00:00:00 GMT");
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(format_http_date(*r1), "Thu, 01 Jan 1970 00:00:00 GMT");

    auto r2 = parse_http_date("Saturday, 01-Jan-00 00:00:00 GMT");
    ASSERT_TRUE(r2.has_value());
    EXPECT_EQ(format_http_date(*r2), "Sat, 01 Jan 2000 00:00:00 GMT");

    auto r3 = parse_http_date("Monday, 01-Jan-25 00:00:00 GMT");
    ASSERT_TRUE(r3.has_value());
    EXPECT_EQ(format_http_date(*r3), "Wed, 01 Jan 2025 00:00:00 GMT");
}

// ============================================================================
// ANSI C asctime Format Tests
// ============================================================================

TEST(HTTPDateTest, ParseAnsiCAsctime) {
    // ANSI C asctime() format
    auto result = parse_http_date("Sun Nov  6 08:49:37 1994");
    ASSERT_TRUE(result.has_value());

    std::string formatted = format_http_date(*result);
    EXPECT_EQ(formatted, "Sun, 06 Nov 1994 08:49:37 GMT");
}

TEST(HTTPDateTest, ParseAnsiCSingleDigitDay) {
    // Single digit day with extra space
    auto result = parse_http_date("Mon Jan  1 00:00:00 2024");
    ASSERT_TRUE(result.has_value());

    std::string formatted = format_http_date(*result);
    EXPECT_EQ(formatted, "Mon, 01 Jan 2024 00:00:00 GMT");
}

TEST(HTTPDateTest, ParseAnsiCDoubleDigitDay) {
    // Double digit day
    auto result = parse_http_date("Fri Dec 15 14:30:00 2023");
    ASSERT_TRUE(result.has_value());

    std::string formatted = format_http_date(*result);
    EXPECT_EQ(formatted, "Fri, 15 Dec 2023 14:30:00 GMT");
}

// ============================================================================
// Format Generation Tests
// ============================================================================

TEST(HTTPDateTest, FormatHttpDate) {
    auto time = make_http_time(1994, 11, 6, 8, 49, 37);
    std::string formatted = format_http_date(time);
    EXPECT_EQ(formatted, "Sun, 06 Nov 1994 08:49:37 GMT");
}

TEST(HTTPDateTest, FormatHttpDateNow) {
    std::string formatted = format_http_date_now();
    // Should produce a valid RFC 1123 date
    EXPECT_TRUE(is_http_date(formatted));
    EXPECT_TRUE(formatted.ends_with(" GMT"));
    EXPECT_EQ(formatted.length(), 29);  // "Sun, 06 Nov 1994 08:49:37 GMT"
}

TEST(HTTPDateTest, RoundTrip) {
    std::vector<std::string> dates = {
        "Mon, 01 Jan 2024 00:00:00 GMT",
        "Thu, 29 Feb 2024 12:30:45 GMT",   // 2024-02-29 is Thursday
        "Fri, 31 Dec 1999 23:59:59 GMT",   // 1999-12-31 is Friday
        "Thu, 15 Jun 2023 10:20:30 GMT",
        "Thu, 01 Jan 1970 00:00:00 GMT",   // 1970-01-01 is Thursday
    };

    for (const auto& date_str : dates) {
        auto parsed = parse_http_date(date_str);
        ASSERT_TRUE(parsed.has_value()) << "Failed to parse: " << date_str;

        std::string formatted = format_http_date(*parsed);
        EXPECT_EQ(formatted, date_str) << "Round-trip failed for: " << date_str;
    }
}

// ============================================================================
// Date Utilities Tests
// ============================================================================

TEST(HTTPDateTest, MakeHttpTime) {
    auto time1 = make_http_time(2024, 1, 1, 0, 0, 0);
    auto time2 = make_http_time(2024, 1, 1);

    EXPECT_EQ(time1, time2);

    // Unix epoch
    auto epoch = make_http_time(1970, 1, 1, 0, 0, 0);
    EXPECT_EQ(to_time_t(epoch), 0);
}

TEST(HTTPDateTest, ToTimeT) {
    auto time = make_http_time(2024, 1, 1, 0, 0, 0);
    std::time_t tt = to_time_t(time);

    auto back = to_http_time(tt);
    EXPECT_EQ(time, back);
}

TEST(HTTPDateTest, IsExpired) {
    auto now = http_time_now();

    auto past = now - std::chrono::hours(1);
    auto future = now + std::chrono::hours(1);

    EXPECT_TRUE(is_expired(past));
    EXPECT_FALSE(is_expired(future));

    // With reference time
    EXPECT_TRUE(is_expired(past, now));
    EXPECT_FALSE(is_expired(future, now));
    EXPECT_FALSE(is_expired(now, now));  // Same time is not expired
}

TEST(HTTPDateTest, SecondsUntil) {
    auto now = http_time_now();
    auto future = now + std::chrono::seconds(100);

    auto secs = seconds_until(future);
    // Should be approximately 100 seconds
    EXPECT_GE(secs.count(), 95);
    EXPECT_LE(secs.count(), 105);
}

TEST(HTTPDateTest, CalculateAge) {
    auto now = http_time_now();
    auto last_modified = now - std::chrono::seconds(3600);

    auto age = calculate_age(last_modified, now);
    EXPECT_EQ(age.count(), 3600);
}

// ============================================================================
// Validation Tests
// ============================================================================

TEST(HTTPDateTest, IsValidDate) {
    // Valid dates
    EXPECT_TRUE(is_valid_date(2024, 1, 1, 0, 0, 0));
    EXPECT_TRUE(is_valid_date(2024, 12, 31, 23, 59, 59));
    EXPECT_TRUE(is_valid_date(2024, 2, 29, 12, 0, 0));  // Leap year
    EXPECT_TRUE(is_valid_date(2023, 2, 28, 12, 0, 0));  // Non-leap year

    // Invalid dates
    EXPECT_FALSE(is_valid_date(2024, 0, 1, 0, 0, 0));   // Month 0
    EXPECT_FALSE(is_valid_date(2024, 13, 1, 0, 0, 0));  // Month 13
    EXPECT_FALSE(is_valid_date(2024, 1, 0, 0, 0, 0));   // Day 0
    EXPECT_FALSE(is_valid_date(2024, 1, 32, 0, 0, 0));  // Day 32
    EXPECT_FALSE(is_valid_date(2024, 4, 31, 0, 0, 0));  // April 31
    EXPECT_FALSE(is_valid_date(2023, 2, 29, 0, 0, 0));  // Feb 29 in non-leap year
    EXPECT_FALSE(is_valid_date(2024, 1, 1, 24, 0, 0));  // Hour 24
    EXPECT_FALSE(is_valid_date(2024, 1, 1, 0, 60, 0));  // Minute 60
    EXPECT_FALSE(is_valid_date(2024, 1, 1, 0, 0, 60));  // Second 60
    EXPECT_FALSE(is_valid_date(1969, 1, 1, 0, 0, 0));   // Year before Unix epoch
}

TEST(HTTPDateTest, IsHttpDate) {
    EXPECT_TRUE(is_http_date("Sun, 06 Nov 1994 08:49:37 GMT"));
    EXPECT_TRUE(is_http_date("Sunday, 06-Nov-94 08:49:37 GMT"));
    EXPECT_TRUE(is_http_date("Sun Nov  6 08:49:37 1994"));

    EXPECT_FALSE(is_http_date(""));
    EXPECT_FALSE(is_http_date("not a date"));
    EXPECT_FALSE(is_http_date("Sun, 99 Nov 1994 08:49:37 GMT"));  // Invalid day
}

// ============================================================================
// Error Handling Tests
// ============================================================================

TEST(HTTPDateTest, ParseInvalidDates) {
    // Empty string
    auto r1 = parse_http_date("");
    EXPECT_FALSE(r1.has_value());

    // Invalid format
    auto r2 = parse_http_date("not a date");
    EXPECT_FALSE(r2.has_value());

    // Invalid month
    auto r3 = parse_http_date("Sun, 06 Xxx 1994 08:49:37 GMT");
    EXPECT_FALSE(r3.has_value());

    // Invalid day (out of range)
    auto r4 = parse_http_date("Sun, 99 Nov 1994 08:49:37 GMT");
    EXPECT_FALSE(r4.has_value());

    // Invalid time
    auto r5 = parse_http_date("Sun, 06 Nov 1994 99:99:99 GMT");
    EXPECT_FALSE(r5.has_value());
}

TEST(HTTPDateTest, ParseHttpDateThrow) {
    EXPECT_NO_THROW(parse_http_date_throw("Sun, 06 Nov 1994 08:49:37 GMT"));
    EXPECT_THROW(parse_http_date_throw(""), std::runtime_error);
    EXPECT_THROW(parse_http_date_throw("invalid"), std::runtime_error);
}

TEST(HTTPDateTest, TryParseHttpDateNoThrow) {
    // Should never throw
    EXPECT_NO_THROW({
        auto r1 = try_parse_http_date("Sun, 06 Nov 1994 08:49:37 GMT");
        EXPECT_TRUE(r1.has_value());
    });

    EXPECT_NO_THROW({
        auto r2 = try_parse_http_date("");
        EXPECT_FALSE(r2.has_value());
    });

    EXPECT_NO_THROW({
        auto r3 = try_parse_http_date("invalid");
        EXPECT_FALSE(r3.has_value());
    });
}

// ============================================================================
// Edge Cases Tests
// ============================================================================

TEST(HTTPDateTest, WhitespaceHandling) {
    // Leading/trailing whitespace
    auto r1 = parse_http_date("  Sun, 06 Nov 1994 08:49:37 GMT  ");
    EXPECT_TRUE(r1.has_value());

    // Multiple spaces (ANSI C format has double space for single digit days)
    auto r2 = parse_http_date("Sun Nov  6 08:49:37 1994");
    EXPECT_TRUE(r2.has_value());
}

TEST(HTTPDateTest, LeapYear) {
    // 2024 is a leap year
    auto r1 = parse_http_date("Thu, 29 Feb 2024 00:00:00 GMT");
    EXPECT_TRUE(r1.has_value());

    // 2023 is not a leap year
    auto r2 = parse_http_date("Wed, 29 Feb 2023 00:00:00 GMT");
    EXPECT_FALSE(r2.has_value());
}

TEST(HTTPDateTest, CenturyTransitions) {
    // Y2K
    auto r1 = parse_http_date("Sat, 01 Jan 2000 00:00:00 GMT");
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(format_http_date(*r1), "Sat, 01 Jan 2000 00:00:00 GMT");

    // 1999 to 2000 transition
    auto r2 = parse_http_date("Fri, 31 Dec 1999 23:59:59 GMT");
    ASSERT_TRUE(r2.has_value());
    EXPECT_EQ(format_http_date(*r2), "Fri, 31 Dec 1999 23:59:59 GMT");
}

// ============================================================================
// Month and Weekday Utilities Tests
// ============================================================================

TEST(MonthWeekdayTest, MonthNames) {
    EXPECT_STREQ(detail::month_name(1), "January");
    EXPECT_STREQ(detail::month_name(12), "December");
    EXPECT_STREQ(detail::month_abbr(1), "Jan");
    EXPECT_STREQ(detail::month_abbr(12), "Dec");
    EXPECT_STREQ(detail::month_name(0), "");  // Invalid
    EXPECT_STREQ(detail::month_name(13), ""); // Invalid
}

TEST(MonthWeekdayTest, WeekdayNames) {
    EXPECT_STREQ(detail::weekday_name(0), "Sunday");
    EXPECT_STREQ(detail::weekday_name(6), "Saturday");
    EXPECT_STREQ(detail::weekday_abbr(0), "Sun");
    EXPECT_STREQ(detail::weekday_abbr(6), "Sat");
    EXPECT_STREQ(detail::weekday_name(-1), "");  // Invalid
    EXPECT_STREQ(detail::weekday_name(7), "");   // Invalid
}

TEST(MonthWeekdayTest, ParseMonth) {
    EXPECT_EQ(detail::parse_month("Jan"), 1);
    EXPECT_EQ(detail::parse_month("January"), 1);
    EXPECT_EQ(detail::parse_month("jan"), 1);  // Case insensitive
    EXPECT_EQ(detail::parse_month("JANUARY"), 1);
    EXPECT_EQ(detail::parse_month("Dec"), 12);
    EXPECT_EQ(detail::parse_month("December"), 12);
    EXPECT_FALSE(detail::parse_month("Invalid").has_value());
    EXPECT_FALSE(detail::parse_month("").has_value());
}

TEST(MonthWeekdayTest, ParseWeekday) {
    EXPECT_EQ(detail::parse_weekday("Sun"), 0);
    EXPECT_EQ(detail::parse_weekday("Sunday"), 0);
    EXPECT_EQ(detail::parse_weekday("sun"), 0);  // Case insensitive
    EXPECT_EQ(detail::parse_weekday("Sat"), 6);
    EXPECT_EQ(detail::parse_weekday("Saturday"), 6);
    EXPECT_FALSE(detail::parse_weekday("Invalid").has_value());
    EXPECT_FALSE(detail::parse_weekday("").has_value());
}

} // namespace
} // namespace http
} // namespace mini_http

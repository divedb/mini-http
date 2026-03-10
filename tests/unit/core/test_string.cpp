/**
 * @file test_string.cpp
 * @brief Unit tests for string utilities
 */

#include <mini_http/core/string.hpp>

#include <gtest/gtest.h>

#include <algorithm>

namespace mini_http {
namespace string {
namespace {

// ============================================================================
// Case-insensitive comparison tests
// ============================================================================

TEST(StringTest, IequalsBasic) {
    EXPECT_TRUE(iequals("", ""));
    EXPECT_TRUE(iequals("hello", "hello"));
    EXPECT_TRUE(iequals("HELLO", "hello"));
    EXPECT_TRUE(iequals("HeLLo", "hElLo"));
    EXPECT_TRUE(iequals("Content-Type", "content-type"));
    EXPECT_TRUE(iequals("CONTENT-TYPE", "content-type"));
}

TEST(StringTest, IequalsDifferent) {
    EXPECT_FALSE(iequals("hello", "world"));
    EXPECT_FALSE(iequals("hello", "hello!"));
    EXPECT_FALSE(iequals("hello", "hell"));
    EXPECT_FALSE(iequals("Content-Type", "content-length"));
}

TEST(StringTest, IequalChar) {
    EXPECT_TRUE(iequal_char('a', 'a'));
    EXPECT_TRUE(iequal_char('A', 'a'));
    EXPECT_TRUE(iequal_char('a', 'A'));
    EXPECT_TRUE(iequal_char('Z', 'z'));
    EXPECT_FALSE(iequal_char('a', 'b'));
    EXPECT_FALSE(iequal_char('A', 'b'));
}

TEST(StringTest, ILess) {
    EXPECT_TRUE(iless("abc", "abd"));
    EXPECT_TRUE(iless("ABC", "abd"));
    EXPECT_FALSE(iless("abd", "abc"));
    EXPECT_FALSE(iless("abc", "abc"));
}

TEST(StringTest, Ihash) {
    ihash hasher;
    EXPECT_EQ(hasher("hello"), hasher("HELLO"));
    EXPECT_EQ(hasher("Content-Type"), hasher("content-type"));
    EXPECT_NE(hasher("hello"), hasher("world"));
}

// ============================================================================
// Trim tests
// ============================================================================

TEST(StringTest, Ltrim) {
    EXPECT_EQ(ltrim(""), "");
    EXPECT_EQ(ltrim("hello"), "hello");
    EXPECT_EQ(ltrim("  hello"), "hello");
    EXPECT_EQ(ltrim("\t\n hello"), "hello");
    EXPECT_EQ(ltrim("   "), "");
}

TEST(StringTest, Rtrim) {
    EXPECT_EQ(rtrim(""), "");
    EXPECT_EQ(rtrim("hello"), "hello");
    EXPECT_EQ(rtrim("hello  "), "hello");
    EXPECT_EQ(rtrim("hello \t\n"), "hello");
    EXPECT_EQ(rtrim("   "), "");
}

TEST(StringTest, Trim) {
    EXPECT_EQ(trim(""), "");
    EXPECT_EQ(trim("hello"), "hello");
    EXPECT_EQ(trim("  hello  "), "hello");
    EXPECT_EQ(trim("\t\n hello \t\n"), "hello");
    EXPECT_EQ(trim("   "), "");
    EXPECT_EQ(trim("  hello world  "), "hello world");
}

TEST(StringTest, TrimInplace) {
    std::string s = "  hello  ";
    trim_inplace(s);
    EXPECT_EQ(s, "hello");

    s = "\t\n hello \t\n";
    trim_inplace(s);
    EXPECT_EQ(s, "hello");

    s = "   ";
    trim_inplace(s);
    EXPECT_EQ(s, "");
}

// ============================================================================
// Split tests
// ============================================================================

TEST(StringTest, SplitChar) {
    auto result = split("a,b,c", ',');
    ASSERT_EQ(result.size(), 3u);
    EXPECT_EQ(result[0], "a");
    EXPECT_EQ(result[1], "b");
    EXPECT_EQ(result[2], "c");
}

TEST(StringTest, SplitEmpty) {
    auto result = split("", ',');
    EXPECT_TRUE(result.empty());
}

TEST(StringTest, SplitNoDelimiter) {
    auto result = split("hello", ',');
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result[0], "hello");
}

TEST(StringTest, SplitConsecutiveDelimiters) {
    auto result = split("a,,b", ',');
    ASSERT_EQ(result.size(), 3u);
    EXPECT_EQ(result[0], "a");
    EXPECT_EQ(result[1], "");
    EXPECT_EQ(result[2], "b");
}

TEST(StringTest, SplitTrailingDelimiter) {
    auto result = split("a,b,", ',');
    ASSERT_EQ(result.size(), 3u);
    EXPECT_EQ(result[0], "a");
    EXPECT_EQ(result[1], "b");
    EXPECT_EQ(result[2], "");
}

TEST(StringTest, SplitStringDelimiter) {
    auto result = split("a::b::c", "::");
    ASSERT_EQ(result.size(), 3u);
    EXPECT_EQ(result[0], "a");
    EXPECT_EQ(result[1], "b");
    EXPECT_EQ(result[2], "c");
}

TEST(StringTest, SplitAndTrim) {
    auto result = split_and_trim("a, b , c", ',');
    ASSERT_EQ(result.size(), 3u);
    EXPECT_EQ(result[0], "a");
    EXPECT_EQ(result[1], "b");
    EXPECT_EQ(result[2], "c");
}

// ============================================================================
// Prefix/Suffix tests
// ============================================================================

TEST(StringTest, StartsWith) {
    EXPECT_TRUE(starts_with("hello world", "hello"));
    EXPECT_TRUE(starts_with("hello", "hello"));
    EXPECT_TRUE(starts_with("hello", ""));
    EXPECT_FALSE(starts_with("hello", "world"));
    EXPECT_FALSE(starts_with("hi", "hello"));
}

TEST(StringTest, EndsWith) {
    EXPECT_TRUE(ends_with("hello world", "world"));
    EXPECT_TRUE(ends_with("hello", "hello"));
    EXPECT_TRUE(ends_with("hello", ""));
    EXPECT_FALSE(ends_with("hello", "world"));
    EXPECT_FALSE(ends_with("hi", "hello"));
}

TEST(StringTest, IStartsWith) {
    EXPECT_TRUE(istarts_with("Hello World", "hello"));
    EXPECT_TRUE(istarts_with("HELLO", "hello"));
    EXPECT_FALSE(istarts_with("hello", "world"));
}

TEST(StringTest, IEndsWith) {
    EXPECT_TRUE(iends_with("Hello World", "WORLD"));
    EXPECT_TRUE(iends_with("HELLO", "hello"));
    EXPECT_FALSE(iends_with("hello", "world"));
}

// ============================================================================
// Case conversion tests
// ============================================================================

TEST(StringTest, ToLower) {
    EXPECT_EQ(to_lower("HELLO"), "hello");
    EXPECT_EQ(to_lower("Hello World"), "hello world");
    EXPECT_EQ(to_lower("hello"), "hello");
    EXPECT_EQ(to_lower(""), "");
    EXPECT_EQ(to_lower("123ABC"), "123abc");
}

TEST(StringTest, ToUpper) {
    EXPECT_EQ(to_upper("hello"), "HELLO");
    EXPECT_EQ(to_upper("Hello World"), "HELLO WORLD");
    EXPECT_EQ(to_upper("HELLO"), "HELLO");
    EXPECT_EQ(to_upper(""), "");
    EXPECT_EQ(to_upper("123abc"), "123ABC");
}

// ============================================================================
// HTTP token tests
// ============================================================================

TEST(StringTest, IsTokenChar) {
    // Valid token characters
    EXPECT_TRUE(is_token_char('a'));
    EXPECT_TRUE(is_token_char('Z'));
    EXPECT_TRUE(is_token_char('0'));
    EXPECT_TRUE(is_token_char('!'));
    EXPECT_TRUE(is_token_char('#'));
    EXPECT_TRUE(is_token_char('$'));
    EXPECT_TRUE(is_token_char('%'));
    EXPECT_TRUE(is_token_char('&'));
    EXPECT_TRUE(is_token_char('\''));
    EXPECT_TRUE(is_token_char('*'));
    EXPECT_TRUE(is_token_char('+'));
    EXPECT_TRUE(is_token_char('-'));
    EXPECT_TRUE(is_token_char('.'));
    EXPECT_TRUE(is_token_char('^'));
    EXPECT_TRUE(is_token_char('_'));
    EXPECT_TRUE(is_token_char('`'));
    EXPECT_TRUE(is_token_char('|'));
    EXPECT_TRUE(is_token_char('~'));

    // Invalid token characters
    EXPECT_FALSE(is_token_char(' '));
    EXPECT_FALSE(is_token_char('\t'));
    EXPECT_FALSE(is_token_char(':'));
    EXPECT_FALSE(is_token_char(','));
    EXPECT_FALSE(is_token_char('('));
    EXPECT_FALSE(is_token_char(')'));
    EXPECT_FALSE(is_token_char('@'));
    EXPECT_FALSE(is_token_char(';'));
    EXPECT_FALSE(is_token_char('\\'));
    EXPECT_FALSE(is_token_char('"'));
    EXPECT_FALSE(is_token_char('/'));
    EXPECT_FALSE(is_token_char('['));
    EXPECT_FALSE(is_token_char(']'));
    EXPECT_FALSE(is_token_char('?'));
    EXPECT_FALSE(is_token_char('='));
    EXPECT_FALSE(is_token_char('{'));
    EXPECT_FALSE(is_token_char('}'));
    EXPECT_FALSE(is_token_char('\0'));
    EXPECT_FALSE(is_token_char('\x7f'));
}

TEST(StringTest, IsToken) {
    EXPECT_TRUE(is_token("Content-Type"));
    EXPECT_TRUE(is_token("Host"));
    EXPECT_TRUE(is_token("X-Custom-Header"));
    EXPECT_TRUE(is_token("a"));
    EXPECT_TRUE(is_token("abc123"));

    EXPECT_FALSE(is_token(""));
    EXPECT_FALSE(is_token("Content Type"));  // Space not allowed
    EXPECT_FALSE(is_token("Header:Value"));  // Colon not allowed
    EXPECT_FALSE(is_token("Header(Value)")); // Parentheses not allowed
}

// ============================================================================
// Hex digit tests
// ============================================================================

TEST(StringTest, IsHexDigit) {
    EXPECT_TRUE(is_hex_digit('0'));
    EXPECT_TRUE(is_hex_digit('9'));
    EXPECT_TRUE(is_hex_digit('a'));
    EXPECT_TRUE(is_hex_digit('f'));
    EXPECT_TRUE(is_hex_digit('A'));
    EXPECT_TRUE(is_hex_digit('F'));

    EXPECT_FALSE(is_hex_digit('g'));
    EXPECT_FALSE(is_hex_digit('G'));
    EXPECT_FALSE(is_hex_digit('-'));
    EXPECT_FALSE(is_hex_digit(' '));
}

TEST(StringTest, HexDigitValue) {
    EXPECT_EQ(hex_digit_value('0'), 0);
    EXPECT_EQ(hex_digit_value('9'), 9);
    EXPECT_EQ(hex_digit_value('a'), 10);
    EXPECT_EQ(hex_digit_value('f'), 15);
    EXPECT_EQ(hex_digit_value('A'), 10);
    EXPECT_EQ(hex_digit_value('F'), 15);
    EXPECT_EQ(hex_digit_value('g'), -1);
    EXPECT_EQ(hex_digit_value(' '), -1);
}

} // namespace
} // namespace string
} // namespace mini_http

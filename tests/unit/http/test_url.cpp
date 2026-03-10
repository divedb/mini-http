/**
 * @file test_url.cpp
 * @brief Unit tests for URL parsing and manipulation
 */

#include <mini_http/http/url.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// URL Encoding/Decoding Tests
// ============================================================================

TEST(URLEncodeTest, NoEncodingNeeded) {
    EXPECT_EQ(url_encode("hello"), "hello");
    EXPECT_EQ(url_encode("test123"), "test123");
    EXPECT_EQ(url_encode("a-b_c.d~e"), "a-b_c.d~e");
}

TEST(URLEncodeTest, BasicEncoding) {
    EXPECT_EQ(url_encode("hello world"), "hello%20world");
    EXPECT_EQ(url_encode("a&b"), "a%26b");
    EXPECT_EQ(url_encode("a=b"), "a%3Db");
}

TEST(URLEncodeTest, SpecialCharacters) {
    EXPECT_EQ(url_encode("hello!"), "hello%21");
    EXPECT_EQ(url_encode("test@example"), "test%40example");
    EXPECT_EQ(url_encode("100%"), "100%25");
}

TEST(URLEncodeTest, SlashHandling) {
    EXPECT_EQ(url_encode("/path/to/file", true), "%2Fpath%2Fto%2Ffile");
    EXPECT_EQ(url_encode("/path/to/file", false), "/path/to/file");
}

TEST(URLEncodeTest, NonASCII) {
    // UTF-8 bytes will be encoded
    EXPECT_EQ(url_encode("\xC2\xA9"), "%C2%A9");  // © symbol
}

TEST(URLDecodeTest, NoDecodingNeeded) {
    auto result = url_decode("hello");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "hello");
}

TEST(URLDecodeTest, BasicDecoding) {
    auto result = url_decode("hello%20world");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "hello world");
}

TEST(URLDecodeTest, PlusAsSpace) {
    auto result = url_decode("hello+world");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "hello world");
}

TEST(URLDecodeTest, MixedCase) {
    auto result = url_decode("hello%2fworld");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "hello/world");

    result = url_decode("hello%2FWORLD");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "hello/WORLD");
}

TEST(URLDecodeTest, SpecialCharacters) {
    auto result = url_decode("%21%40%23%24");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "!@#$");
}

TEST(URLDecodeTest, InvalidEncoding) {
    // Incomplete encoding
    auto result = url_decode("hello%");
    EXPECT_FALSE(result.has_value());

    // Invalid hex
    result = url_decode("hello%GG");
    EXPECT_FALSE(result.has_value());

    // Only one hex digit
    result = url_decode("hello%2");
    EXPECT_FALSE(result.has_value());
}

TEST(URLDecodeTest, RoundTrip) {
    std::string original = "Hello, World! @#$%^&*()";
    std::string encoded = url_encode(original);
    auto decoded = url_decode(encoded);
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(*decoded, original);
}

// ============================================================================
// Query String Tests
// ============================================================================

TEST(QueryParamsTest, EmptyQuery) {
    query_params params("");
    EXPECT_TRUE(params.empty());
    EXPECT_EQ(params.size(), 0);
}

TEST(QueryParamsTest, SingleParam) {
    query_params params("key=value");
    EXPECT_FALSE(params.empty());
    EXPECT_EQ(params.size(), 1);

    auto value = params.get("key");
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(*value, "value");
}

TEST(QueryParamsTest, MultipleParams) {
    query_params params("a=1&b=2&c=3");
    EXPECT_EQ(params.size(), 3);

    EXPECT_EQ(*params.get("a"), "1");
    EXPECT_EQ(*params.get("b"), "2");
    EXPECT_EQ(*params.get("c"), "3");
}

TEST(QueryParamsTest, WithLeadingQuestionMark) {
    query_params params("?a=1&b=2");
    EXPECT_EQ(params.size(), 2);
    EXPECT_EQ(*params.get("a"), "1");
}

TEST(QueryParamsTest, KeyWithoutValue) {
    query_params params("flag&key=value");
    EXPECT_EQ(params.size(), 2);

    auto flag = params.get("flag");
    ASSERT_TRUE(flag.has_value());
    EXPECT_TRUE(flag->empty());

    EXPECT_EQ(*params.get("key"), "value");
}

TEST(QueryParamsTest, EmptyValue) {
    query_params params("key=");
    EXPECT_EQ(params.size(), 1);

    auto value = params.get("key");
    ASSERT_TRUE(value.has_value());
    EXPECT_TRUE(value->empty());
}

TEST(QueryParamsTest, MultipleValuesForSameKey) {
    query_params params("key=1&key=2&key=3");
    EXPECT_EQ(params.size(), 3);
    EXPECT_EQ(params.count("key"), 3);

    EXPECT_EQ(*params.get("key"), "1");  // First value

    auto all = params.get_all("key");
    ASSERT_EQ(all.size(), 3);
    EXPECT_EQ(all[0], "1");
    EXPECT_EQ(all[1], "2");
    EXPECT_EQ(all[2], "3");
}

TEST(QueryParamsTest, EncodedValues) {
    query_params params("key=hello%20world&url=http%3A%2F%2Fexample.com");
    EXPECT_EQ(*params.get("key"), "hello world");
    EXPECT_EQ(*params.get("url"), "http://example.com");
}

TEST(QueryParamsTest, Contains) {
    query_params params("a=1&b=2");
    EXPECT_TRUE(params.contains("a"));
    EXPECT_TRUE(params.contains("b"));
    EXPECT_FALSE(params.contains("c"));
}

TEST(QueryParamsTest, Add) {
    query_params params;
    params.add("key", "value");
    EXPECT_EQ(params.size(), 1);
    EXPECT_EQ(*params.get("key"), "value");
}

TEST(QueryParamsTest, Set) {
    query_params params;
    params.add("key", "value1");
    params.add("key", "value2");
    EXPECT_EQ(params.count("key"), 2);

    params.set("key", "new");
    EXPECT_EQ(params.count("key"), 1);
    EXPECT_EQ(*params.get("key"), "new");
}

TEST(QueryParamsTest, Erase) {
    query_params params("a=1&b=2&a=3");
    EXPECT_EQ(params.erase("a"), 2);
    EXPECT_EQ(params.size(), 1);
    EXPECT_FALSE(params.contains("a"));
    EXPECT_TRUE(params.contains("b"));
}

TEST(QueryParamsTest, ToString) {
    query_params params;
    params.add("a", "1");
    params.add("b", "hello world");
    params.add("c", "test");

    std::string str = params.to_string();
    EXPECT_EQ(str, "a=1&b=hello%20world&c=test");
}

TEST(QueryParamsTest, Clear) {
    query_params params("a=1&b=2");
    EXPECT_FALSE(params.empty());

    params.clear();
    EXPECT_TRUE(params.empty());
}

// ============================================================================
// URL Parsing Tests
// ============================================================================

TEST(URLParseTest, AbsoluteURL) {
    auto result = url::parse("http://example.com/path");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_TRUE(u.is_absolute());
    EXPECT_EQ(u.scheme(), "http");
    EXPECT_EQ(u.host(), "example.com");
    EXPECT_EQ(u.path(), "/path");
    EXPECT_EQ(u.port(), 0);
    EXPECT_EQ(u.effective_port(), 80);
}

TEST(URLParseTest, URLWithPort) {
    auto result = url::parse("http://example.com:8080/path");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.port(), 8080);
    EXPECT_EQ(u.effective_port(), 8080);
}

TEST(URLParseTest, HTTPS) {
    auto result = url::parse("https://secure.example.com/");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.scheme(), "https");
    EXPECT_EQ(u.host(), "secure.example.com");
    EXPECT_EQ(u.effective_port(), 443);
}

TEST(URLParseTest, WithQuery) {
    auto result = url::parse("http://example.com/path?key=value&foo=bar");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.query(), "key=value&foo=bar");
    EXPECT_EQ(*u.query_params().get("key"), "value");
    EXPECT_EQ(*u.query_params().get("foo"), "bar");
}

TEST(URLParseTest, WithFragment) {
    auto result = url::parse("http://example.com/path#section");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.fragment(), "section");
}

TEST(URLParseTest, WithQueryAndFragment) {
    auto result = url::parse("http://example.com/path?a=1#frag");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.query(), "a=1");
    EXPECT_EQ(u.fragment(), "frag");
}

TEST(URLParseTest, RelativePath) {
    auto result = url::parse("/path/to/resource");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_TRUE(u.is_relative());
    EXPECT_FALSE(u.is_absolute());
    EXPECT_EQ(u.path(), "/path/to/resource");
    EXPECT_TRUE(u.scheme().empty());
    EXPECT_TRUE(u.host().empty());
}

TEST(URLParseTest, QueryOnly) {
    auto result = url::parse("?key=value");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.query(), "key=value");
}

TEST(URLParseTest, Userinfo) {
    auto result = url::parse("http://user:pass@example.com/");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.userinfo(), "user:pass");
    EXPECT_EQ(u.host(), "example.com");
}

TEST(URLParseTest, IPv4Host) {
    auto result = url::parse("http://192.168.1.1:8080/");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.host(), "192.168.1.1");
    EXPECT_EQ(u.port(), 8080);
}

TEST(URLParseTest, IPv6Host) {
    auto result = url::parse("http://[::1]:8080/");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.host(), "[::1]");
    EXPECT_EQ(u.port(), 8080);
}

TEST(URLParseTest, DefaultPath) {
    auto result = url::parse("http://example.com");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    EXPECT_EQ(u.path(), "/");
}

TEST(URLParseTest, EmptyURL) {
    auto result = url::parse("");
    ASSERT_TRUE(result.has_value());

    const auto& u = *result;
    // Empty string results in default path "/"
    EXPECT_FALSE(u.empty());
    EXPECT_EQ(u.path(), "/");
    EXPECT_TRUE(u.scheme().empty());
    EXPECT_TRUE(u.host().empty());
}

// ============================================================================
// URL Construction Tests
// ============================================================================

TEST(URLMakeTest, BasicConstruction) {
    url u = url::make("http", "example.com", "/path", 8080);

    EXPECT_EQ(u.scheme(), "http");
    EXPECT_EQ(u.host(), "example.com");
    EXPECT_EQ(u.path(), "/path");
    EXPECT_EQ(u.port(), 8080);
}

TEST(URLMakeTest, DefaultPort) {
    url u = url::make("http", "example.com", "/");

    EXPECT_EQ(u.port(), 0);
    EXPECT_EQ(u.effective_port(), 80);
}

TEST(URLMakeTest, WithUserinfo) {
    url u = url::make("http", "example.com", "/", 0, "user:pass");
    EXPECT_EQ(u.userinfo(), "user:pass");
}

// ============================================================================
// URL Conversion Tests
// ============================================================================

TEST(URLToStringTest, BasicURL) {
    url u = url::make("http", "example.com", "/path");

    EXPECT_EQ(u.to_string(), "http://example.com/path");
}

TEST(URLToStringTest, WithPort) {
    url u = url::make("http", "example.com", "/", 8080);

    EXPECT_EQ(u.to_string(), "http://example.com:8080/");
}

TEST(URLToStringTest, DefaultPortOmitted) {
    url u = url::make("http", "example.com", "/", 80);

    // Default port should be omitted
    EXPECT_EQ(u.to_string(), "http://example.com/");
}

TEST(URLToStringTest, WithQuery) {
    auto result = url::parse("http://example.com/?a=1");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->to_string(), "http://example.com/?a=1");
}

TEST(URLToStringTest, WithFragment) {
    auto result = url::parse("http://example.com/#section");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->to_string(), "http://example.com/#section");
}

TEST(URLRequestTargetTest, PathOnly) {
    url u = url::make("http", "example.com", "/path");

    EXPECT_EQ(u.request_target(), "/path");
}

TEST(URLRequestTargetTest, WithQuery) {
    auto result = url::parse("http://example.com/path?a=1&b=2");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->request_target(), "/path?a=1&b=2");
}

// ============================================================================
// Path Operations Tests
// ============================================================================

TEST(PathNormalizeTest, SingleDot) {
    url u = url::make("http", "example.com", "/a/./b");
    u.normalize_path();

    EXPECT_EQ(u.path(), "/a/b");
}

TEST(PathNormalizeTest, DoubleDot) {
    url u = url::make("http", "example.com", "/a/b/../c");
    u.normalize_path();

    EXPECT_EQ(u.path(), "/a/c");
}

TEST(PathNormalizeTest, MultipleDoubleDot) {
    url u = url::make("http", "example.com", "/a/b/../../c");
    u.normalize_path();

    EXPECT_EQ(u.path(), "/c");
}

TEST(PathNormalizeTest, LeadingDoubleDot) {
    url u = url::make("http", "example.com", "/../a");
    u.normalize_path();

    // .. at root should be ignored
    EXPECT_EQ(u.path(), "/a");
}

TEST(PathNormalizeTest, ComplexPath) {
    url u = url::make("http", "example.com", "/a/./b/../c/./d/../e");
    u.normalize_path();

    EXPECT_EQ(u.path(), "/a/c/e");
}

TEST(PathAppendTest, BasicAppend) {
    url u = url::make("http", "example.com", "/api");
    u.append_path("users");

    EXPECT_EQ(u.path(), "/api/users");
}

TEST(PathAppendTest, WithEncoding) {
    url u = url::make("http", "example.com", "/api");
    u.append_path("hello world");

    EXPECT_EQ(u.path(), "/api/hello%20world");
}

// ============================================================================
// URL Join Tests
// ============================================================================

TEST(URLJoinTest, RelativePath) {
    url base = url::make("http", "example.com", "/api/v1/");

    url result = base.join("users");
    EXPECT_EQ(result.path(), "/api/v1/users");
}

TEST(URLJoinTest, AbsolutePath) {
    url base = url::make("http", "example.com", "/api/v1/");

    url result = base.join("/users");
    EXPECT_EQ(result.path(), "/users");
}

TEST(URLJoinTest, FullURL) {
    url base = url::make("http", "example.com", "/api/");

    url result = base.join("http://other.com/path");
    EXPECT_EQ(result.host(), "other.com");
    EXPECT_EQ(result.path(), "/path");
}

TEST(URLJoinTest, WithQuery) {
    url base = url::make("http", "example.com", "/api/");

    url result = base.join("users?id=123");
    EXPECT_EQ(result.path(), "/api/users");
    EXPECT_EQ(result.query(), "id=123");
}

TEST(URLJoinTest, WithFragment) {
    url base = url::make("http", "example.com", "/api/");

    url result = base.join("#section");
    EXPECT_EQ(result.fragment(), "section");
}

// ============================================================================
// Utility Function Tests
// ============================================================================

TEST(PathUtilsTest, SplitPath) {
    auto segments = split_path("/api/v1/users");

    ASSERT_EQ(segments.size(), 3);
    EXPECT_EQ(segments[0], "api");
    EXPECT_EQ(segments[1], "v1");
    EXPECT_EQ(segments[2], "users");
}

TEST(PathUtilsTest, SplitPathEmpty) {
    auto segments = split_path("/");
    EXPECT_TRUE(segments.empty());
}

TEST(PathUtilsTest, JoinPath) {
    std::vector<std::string> segments = {"api", "v1", "users"};

    EXPECT_EQ(join_path(segments), "/api/v1/users");
}

TEST(PathUtilsTest, GetExtension) {
    EXPECT_EQ(get_extension("/path/to/file.html"), ".html");
    EXPECT_EQ(get_extension("/path/to/file.min.js"), ".js");
    EXPECT_EQ(get_extension("/path/to/file"), "");
    EXPECT_EQ(get_extension("/.hidden"), "");
    EXPECT_EQ(get_extension("/path.with.dots/file.txt"), ".txt");
}

TEST(PathUtilsTest, GetFilename) {
    EXPECT_EQ(get_filename("/path/to/file.txt"), "file.txt");
    EXPECT_EQ(get_filename("/file.txt"), "file.txt");
    EXPECT_EQ(get_filename("file.txt"), "file.txt");
    EXPECT_EQ(get_filename("/path/to/"), "");
}

TEST(PathUtilsTest, GetDirectory) {
    EXPECT_EQ(get_directory("/path/to/file.txt"), "/path/to/");
    EXPECT_EQ(get_directory("/file.txt"), "/");
    EXPECT_EQ(get_directory("file.txt"), "/");
}

TEST(SchemeUtilsTest, IsValidScheme) {
    EXPECT_TRUE(is_valid_scheme("http"));
    EXPECT_TRUE(is_valid_scheme("https"));
    EXPECT_TRUE(is_valid_scheme("HTTP"));
    EXPECT_TRUE(is_valid_scheme("my-scheme"));
    EXPECT_TRUE(is_valid_scheme("my.scheme"));
    EXPECT_TRUE(is_valid_scheme("my+scheme"));

    EXPECT_FALSE(is_valid_scheme(""));
    EXPECT_FALSE(is_valid_scheme("1scheme"));  // Can't start with digit
    EXPECT_FALSE(is_valid_scheme("-scheme"));
    EXPECT_FALSE(is_valid_scheme("scheme space"));
}

TEST(SchemeUtilsTest, DefaultPort) {
    EXPECT_EQ(default_port_for_scheme("http"), 80);
    EXPECT_EQ(default_port_for_scheme("https"), 443);
    EXPECT_EQ(default_port_for_scheme("ftp"), 21);
    EXPECT_EQ(default_port_for_scheme("unknown"), 0);
}

// ============================================================================
// Comparison Tests
// ============================================================================

TEST(URLComparisonTest, Equal) {
    url u1 = url::make("http", "example.com", "/path", 8080);
    url u2 = url::make("http", "example.com", "/path", 8080);

    EXPECT_TRUE(u1 == u2);
    EXPECT_FALSE(u1 != u2);
}

TEST(URLComparisonTest, DifferentScheme) {
    url u1 = url::make("http", "example.com", "/");
    url u2 = url::make("https", "example.com", "/");

    EXPECT_TRUE(u1 != u2);
    EXPECT_FALSE(u1 == u2);
}

TEST(URLComparisonTest, DifferentPath) {
    url u1 = url::make("http", "example.com", "/path1");
    url u2 = url::make("http", "example.com", "/path2");

    EXPECT_TRUE(u1 != u2);
}

} // namespace
} // namespace http
} // namespace mini_http

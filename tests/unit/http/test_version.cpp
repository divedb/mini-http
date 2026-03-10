/**
 * @file test_version.cpp
 * @brief Unit tests for HTTP version
 */

#include <mini_http/http/version.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// Version string tests
// ============================================================================

TEST(VersionTest, ToString) {
    EXPECT_EQ(to_string(version::http_1_0), "HTTP/1.0");
    EXPECT_EQ(to_string(version::http_1_1), "HTTP/1.1");
    EXPECT_EQ(to_string(version::unknown), "HTTP/1.0");  // Default fallback
}

TEST(VersionTest, ParseVersion) {
    EXPECT_EQ(parse_version("HTTP/1.0"), version::http_1_0);
    EXPECT_EQ(parse_version("HTTP/1.1"), version::http_1_1);
    EXPECT_EQ(parse_version("HTTP/2.0"), version::unknown);
    EXPECT_EQ(parse_version("HTTP/0.9"), version::unknown);
    EXPECT_EQ(parse_version(""), version::unknown);
    EXPECT_EQ(parse_version("HTTP/1.0 "), version::unknown);  // Extra space
    EXPECT_EQ(parse_version(" http/1.0"), version::unknown);  // Leading space
}

TEST(VersionTest, VersionMajor) {
    EXPECT_EQ(version_major(version::http_1_0), 1);
    EXPECT_EQ(version_major(version::http_1_1), 1);
    EXPECT_EQ(version_major(version::unknown), 0);
}

TEST(VersionTest, VersionMinor) {
    EXPECT_EQ(version_minor(version::http_1_0), 0);
    EXPECT_EQ(version_minor(version::http_1_1), 1);
    EXPECT_EQ(version_minor(version::unknown), 0);
}

TEST(VersionTest, IsHttp1) {
    EXPECT_TRUE(is_http_1(version::http_1_0));
    EXPECT_TRUE(is_http_1(version::http_1_1));
    EXPECT_FALSE(is_http_1(version::unknown));
}

TEST(VersionTest, SupportsKeepAliveByDefault) {
    EXPECT_FALSE(supports_keep_alive_by_default(version::http_1_0));
    EXPECT_TRUE(supports_keep_alive_by_default(version::http_1_1));
}

} // namespace
} // namespace http
} // namespace mini_http

/**
 * @file test_error.cpp
 * @brief Unit tests for error handling
 */

#include <mini_http/core/error.hpp>
#include <mini_http/core/error_category.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace error {
namespace {

TEST(ErrorTest, ErrorCodeCreation) {
    std::error_code ec = make_error_code(code::bad_method);
    EXPECT_TRUE(ec);
    EXPECT_EQ(ec.value(), static_cast<int>(code::bad_method));
}

TEST(ErrorTest, ErrorCategoryNames) {
    EXPECT_STREQ(protocol_category().name(), "mini_http.protocol");
    EXPECT_STREQ(network_category().name(), "mini_http.network");
    EXPECT_STREQ(file_category().name(), "mini_http.file");
    EXPECT_STREQ(general_category().name(), "mini_http.general");
}

TEST(ErrorTest, ProtocolErrorMessages) {
    auto ec = make_error_code(code::bad_method);
    EXPECT_EQ(ec.message(), "invalid HTTP method");

    ec = make_error_code(code::bad_version);
    EXPECT_EQ(ec.message(), "invalid HTTP version");

    ec = make_error_code(code::bad_target);
    EXPECT_EQ(ec.message(), "invalid request target");

    ec = make_error_code(code::bad_header_name);
    EXPECT_EQ(ec.message(), "invalid header field name");

    ec = make_error_code(code::header_too_large);
    EXPECT_EQ(ec.message(), "header section too large");

    ec = make_error_code(code::need_more);
    EXPECT_EQ(ec.message(), "more data needed");
}

TEST(ErrorTest, NetworkErrorMessages) {
    auto ec = make_error_code(code::connection_closed);
    EXPECT_EQ(ec.message(), "connection closed by peer");

    ec = make_error_code(code::timeout);
    EXPECT_EQ(ec.message(), "operation timed out");
}

TEST(ErrorTest, FileErrorMessages) {
    auto ec = make_error_code(code::file_not_found);
    EXPECT_EQ(ec.message(), "file not found");

    ec = make_error_code(code::permission_denied);
    EXPECT_EQ(ec.message(), "permission denied");

    ec = make_error_code(code::path_traversal);
    EXPECT_EQ(ec.message(), "directory traversal attempt detected");
}

TEST(ErrorTest, GeneralErrorMessages) {
    auto ec = make_error_code(code::route_not_found);
    EXPECT_EQ(ec.message(), "no matching route found");

    ec = make_error_code(code::method_not_allowed);
    EXPECT_EQ(ec.message(), "method not allowed");
}

TEST(ErrorTest, ErrorCategoryRouting) {
    // Protocol errors (1-60)
    EXPECT_EQ(&get_category(code::bad_method), &protocol_category());
    EXPECT_EQ(&get_category(code::need_more), &protocol_category());

    // Network errors (71-90)
    EXPECT_EQ(&get_category(code::connection_closed), &network_category());
    EXPECT_EQ(&get_category(code::timeout), &network_category());

    // File errors (91-110)
    EXPECT_EQ(&get_category(code::file_not_found), &file_category());
    EXPECT_EQ(&get_category(code::path_traversal), &file_category());

    // General errors (121+)
    EXPECT_EQ(&get_category(code::route_not_found), &general_category());
    EXPECT_EQ(&get_category(code::unknown), &general_category());
}

TEST(ErrorTest, ErrorCodeComparison) {
    auto ec1 = make_error_code(code::bad_method);
    auto ec2 = make_error_code(code::bad_method);
    auto ec3 = make_error_code(code::bad_version);

    EXPECT_EQ(ec1, ec2);
    EXPECT_NE(ec1, ec3);
}

TEST(ErrorTest, ErrorCodeConversion) {
    // Test implicit conversion to bool
    std::error_code ec;
    EXPECT_FALSE(ec);

    ec = make_error_code(code::bad_method);
    EXPECT_TRUE(ec);
}

TEST(ErrorTest, ErrorCondition) {
    auto cond = make_error_condition(code::bad_method);
    EXPECT_EQ(cond.value(), static_cast<int>(code::bad_method));
    EXPECT_EQ(cond.category().name(), std::string("mini_http.protocol"));
}

} // namespace
} // namespace error
} // namespace mini_http

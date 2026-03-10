/**
 * @file test_status.cpp
 * @brief Unit tests for HTTP status codes
 */

#include <mini_http/http/status.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// Status code tests
// ============================================================================

TEST(StatusTest, ToInt) {
    EXPECT_EQ(to_int(status::ok), 200);
    EXPECT_EQ(to_int(status::created), 201);
    EXPECT_EQ(to_int(status::no_content), 204);
    EXPECT_EQ(to_int(status::not_found), 404);
    EXPECT_EQ(to_int(status::internal_server_error), 500);
    EXPECT_EQ(to_int(status::service_unavailable), 503);
}

TEST(StatusTest, StatusClass) {
    EXPECT_EQ(status_class(status::ok), 2);
    EXPECT_EQ(status_class(status::created), 2);
    EXPECT_EQ(status_class(status::no_content), 2);
    EXPECT_EQ(status_class(status::not_found), 4);
    EXPECT_EQ(status_class(status::internal_server_error), 5);
}

TEST(StatusTest, IsInformational) {
    EXPECT_TRUE(is_informational(status::continue_));
    EXPECT_TRUE(is_informational(status::switching_protocols));
    EXPECT_FALSE(is_informational(status::ok));
}

TEST(StatusTest, IsSuccessful) {
    EXPECT_TRUE(is_successful(status::ok));
    EXPECT_TRUE(is_successful(status::created));
    EXPECT_TRUE(is_successful(status::no_content));
    EXPECT_FALSE(is_successful(status::not_found));
    EXPECT_FALSE(is_successful(status::internal_server_error));
}

TEST(StatusTest, IsRedirection) {
    EXPECT_TRUE(is_redirection(status::moved_permanently));
    EXPECT_TRUE(is_redirection(status::found));
    EXPECT_TRUE(is_redirection(status::see_other));
    EXPECT_TRUE(is_redirection(status::not_modified));
    EXPECT_FALSE(is_redirection(status::ok));
}

TEST(StatusTest, IsClientError) {
    EXPECT_TRUE(is_client_error(status::bad_request));
    EXPECT_TRUE(is_client_error(status::unauthorized));
    EXPECT_TRUE(is_client_error(status::forbidden));
    EXPECT_TRUE(is_client_error(status::not_found));
    EXPECT_FALSE(is_client_error(status::ok));
}

TEST(StatusTest, IsServerError) {
    EXPECT_TRUE(is_server_error(status::internal_server_error));
    EXPECT_TRUE(is_server_error(status::not_implemented));
    EXPECT_TRUE(is_server_error(status::bad_gateway));
    EXPECT_TRUE(is_server_error(status::service_unavailable));
    EXPECT_FALSE(is_server_error(status::ok));
}

TEST(StatusTest, IsError) {
    EXPECT_TRUE(is_error(status::bad_request));
    EXPECT_TRUE(is_error(status::not_found));
    EXPECT_TRUE(is_error(status::internal_server_error));
    EXPECT_FALSE(is_error(status::ok));
}

TEST(StatusTest, ReasonPhrase) {
    EXPECT_EQ(reason_phrase(status::ok), "OK");
    EXPECT_EQ(reason_phrase(status::created), "Created");
    EXPECT_EQ(reason_phrase(status::not_found), "Not Found");
    EXPECT_EQ(reason_phrase(status::bad_request), "Bad Request");
    EXPECT_EQ(reason_phrase(status::internal_server_error), "Internal Server Error");
    EXPECT_EQ(reason_phrase(status::service_unavailable), "Service Unavailable");

    // Test unknown status
    EXPECT_EQ(reason_phrase(static_cast<status>(999)), "Unknown");
}

TEST(StatusTest, IntToStatus) {
    EXPECT_EQ(int_to_status(200), status::ok);
    EXPECT_EQ(int_to_status(201), status::created);
    EXPECT_EQ(int_to_status(404), status::not_found);
    EXPECT_EQ(int_to_status(500), status::internal_server_error);
}

} // namespace
} // namespace http
} // namespace mini_http

/**
 * @file test_roundtrip.cpp
 * @brief Integration tests for HTTP parser and serializer round-trip
 */

#include <mini_http/http/parser.hpp>
#include <mini_http/http/serializer.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// Request Round-trip Tests
// ============================================================================

class RequestRoundTripTest : public ::testing::TestWithParam<std::string> {};

TEST_P(RequestRoundTripTest, ParseAndSerialize) {
    std::string raw_request = GetParam();

    // Parse
    auto parse_result = parse_request(raw_request);
    ASSERT_TRUE(parse_result.has_value()) << "Failed to parse: " << parse_result.error().message();

    const auto& req = *parse_result;

    // Serialize
    std::string serialized = serialize(req);

    // Parse again
    auto parse_result2 = parse_request(serialized);
    ASSERT_TRUE(parse_result2.has_value()) << "Failed to parse serialized: " << parse_result2.error().message();

    const auto& req2 = *parse_result2;

    // Compare
    EXPECT_EQ(req2.header().method(), req.header().method());
    EXPECT_EQ(req2.header().target(), req.header().target());
    EXPECT_EQ(req2.header().version(), req.header().version());
    EXPECT_EQ(req2.body(), req.body());
}

INSTANTIATE_TEST_SUITE_P(
    BasicRequests,
    RequestRoundTripTest,
    ::testing::Values(
        "GET / HTTP/1.0\r\n\r\n",
        "GET /index.html HTTP/1.1\r\nHost: example.com\r\n\r\n",
        "POST /submit HTTP/1.0\r\nContent-Length: 11\r\n\r\nHello World",
        "GET /path?query=value HTTP/1.1\r\nHost: test\r\nUser-Agent: Test/1.0\r\n\r\n",
        "DELETE /resource/123 HTTP/1.0\r\n\r\n"
    )
);

// ============================================================================
// Response Round-trip Tests
// ============================================================================

class ResponseRoundTripTest : public ::testing::TestWithParam<std::string> {};

TEST_P(ResponseRoundTripTest, ParseAndSerialize) {
    std::string raw_response = GetParam();

    // Parse
    auto parse_result = parse_response(raw_response);
    ASSERT_TRUE(parse_result.has_value()) << "Failed to parse: " << parse_result.error().message();

    const auto& resp = *parse_result;

    // Serialize
    std::string serialized = serialize(resp);

    // Parse again
    auto parse_result2 = parse_response(serialized);
    ASSERT_TRUE(parse_result2.has_value()) << "Failed to parse serialized: " << parse_result2.error().message();

    const auto& resp2 = *parse_result2;

    // Compare
    EXPECT_EQ(resp2.header().status(), resp.header().status());
    EXPECT_EQ(resp2.header().version(), resp.header().version());
    EXPECT_EQ(resp2.body(), resp.body());
}

INSTANTIATE_TEST_SUITE_P(
    BasicResponses,
    ResponseRoundTripTest,
    ::testing::Values(
        "HTTP/1.0 200 OK\r\n\r\n",
        "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n",
        "HTTP/1.0 404 Not Found\r\nContent-Length: 9\r\n\r\nNot Found",
        "HTTP/1.1 201 Created\r\nLocation: /resource/123\r\n\r\n",
        "HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/plain\r\n\r\n"
    )
);

// ============================================================================
// Incremental Parser Tests
// ============================================================================

TEST(IncrementalParserTest, ByteByByteParsing) {
    std::string raw = "GET /test HTTP/1.1\r\nHost: localhost\r\n\r\n";

    request_parser parser;

    for (char c : raw) {
        auto result = parser.consume(std::string_view(&c, 1));
        ASSERT_TRUE(result.has_value()) << "Error at byte: " << c;
    }

    EXPECT_TRUE(parser.is_complete());

    auto req_result = parser.release();
    ASSERT_TRUE(req_result.has_value());
    EXPECT_EQ(req_result->header().method(), method::get);
    EXPECT_EQ(req_result->header().target(), "/test");
}

TEST(IncrementalParserTest, ChunkedParsing) {
    std::string raw = "POST /api HTTP/1.0\r\nContent-Length: 13\r\n\r\nHello, World!";

    request_parser parser;

    // Parse in chunks of 10 bytes
    for (std::size_t i = 0; i < raw.size(); i += 10) {
        std::size_t chunk_size = std::min((std::size_t)10, raw.size() - i);
        auto result = parser.consume(std::string_view(raw.data() + i, chunk_size));
        ASSERT_TRUE(result.has_value()) << "Error at offset " << i;
    }

    EXPECT_TRUE(parser.is_complete());

    auto req_result = parser.release();
    ASSERT_TRUE(req_result.has_value());

    std::string body(req_result->body().begin(), req_result->body().end());
    EXPECT_EQ(body, "Hello, World!");
}

// ============================================================================
// Edge Cases
// ============================================================================

TEST(EdgeCaseTest, EmptyBody) {
    request req(method::get, "/", version::http_1_0);
    std::string serialized = serialize(req);

    auto parse_result = parse_request(serialized);
    ASSERT_TRUE(parse_result.has_value());
    EXPECT_TRUE(parse_result->body().empty());
}

TEST(EdgeCaseTest, LargeHeader) {
    std::string raw = "GET / HTTP/1.0\r\n";
    for (int i = 0; i < 50; ++i) {
        raw += "X-Header-" + std::to_string(i) + ": value" + std::to_string(i) + "\r\n";
    }
    raw += "\r\n";

    auto parse_result = parse_request(raw);
    ASSERT_TRUE(parse_result.has_value());
    EXPECT_EQ(parse_result->header().fields().size(), 50);
}

TEST(EdgeCaseTest, SpecialCharactersInBody) {
    std::string body = "Hello\nWorld\r\n\tTabbed";
    request req(method::post, "/", version::http_1_0);
    req.header().content_length(body.size());
    req.body().assign(body.begin(), body.end());

    std::string serialized = serialize(req);

    auto parse_result = parse_request(serialized);
    ASSERT_TRUE(parse_result.has_value());

    std::string parsed_body(parse_result->body().begin(), parse_result->body().end());
    EXPECT_EQ(parsed_body, body);
}

// ============================================================================
// Performance Stress Test
// ============================================================================

TEST(StressTest, ManyRequests) {
    for (int i = 0; i < 1000; ++i) {
        request_parser parser;
        std::string raw = "GET /test" + std::to_string(i) + " HTTP/1.0\r\n\r\n";

        auto result = parser.consume(raw);
        ASSERT_TRUE(result.has_value());
        EXPECT_TRUE(parser.is_complete());
    }
}

} // namespace
} // namespace http
} // namespace mini_http

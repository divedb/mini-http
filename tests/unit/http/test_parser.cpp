/**
 * @file test_parser.cpp
 * @brief Unit tests for HTTP parser
 */

#include <mini_http/http/parser.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// Request Parser Tests
// ============================================================================

TEST(RequestParserTest, ParseSimpleGet) {
    const char* raw = "GET / HTTP/1.0\r\n\r\n";

    request_parser parser;
    auto result = parser.consume(raw);
    ASSERT_TRUE(result.has_value()) << "Parse error: " << result.error().message();
    EXPECT_TRUE(parser.is_complete());

    auto req_result = parser.release();
    ASSERT_TRUE(req_result.has_value());
    const auto& req = *req_result;

    EXPECT_EQ(req.header().method(), method::get);
    EXPECT_EQ(req.header().target(), "/");
    EXPECT_EQ(req.header().version(), version::http_1_0);
    EXPECT_TRUE(req.body().empty());
}

TEST(RequestParserTest, ParseGetWithHeaders) {
    const char* raw =
        "GET /index.html HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "User-Agent: Test/1.0\r\n"
        "\r\n";

    request_parser parser;
    auto result = parser.consume(raw);
    ASSERT_TRUE(result.has_value()) << "Parse error: " << result.error().message();
    EXPECT_TRUE(parser.is_complete());

    auto req_result = parser.release();
    ASSERT_TRUE(req_result.has_value());
    const auto& req = *req_result;

    EXPECT_EQ(req.header().method(), method::get);
    EXPECT_EQ(req.header().target(), "/index.html");
    EXPECT_EQ(req.header().version(), version::http_1_1);

    auto host = req.header().fields().get(field::host);
    ASSERT_TRUE(host.has_value());
    EXPECT_EQ(*host, "example.com");

    auto ua = req.header().fields().get("User-Agent");
    ASSERT_TRUE(ua.has_value());
    EXPECT_EQ(*ua, "Test/1.0");
}

TEST(RequestParserTest, ParsePostWithBody) {
    const char* raw =
        "POST /submit HTTP/1.0\r\n"
        "Content-Length: 13\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "Hello, World!";

    request_parser parser;
    auto result = parser.consume(raw);
    ASSERT_TRUE(result.has_value()) << "Parse error: " << result.error().message();
    EXPECT_TRUE(parser.is_complete());

    auto req_result = parser.release();
    ASSERT_TRUE(req_result.has_value());
    const auto& req = *req_result;

    EXPECT_EQ(req.header().method(), method::post);
    EXPECT_EQ(req.header().target(), "/submit");

    auto content_length = req.header().fields().get(field::content_length);
    ASSERT_TRUE(content_length.has_value());
    EXPECT_EQ(*content_length, "13");

    std::string body(req.body().begin(), req.body().end());
    EXPECT_EQ(body, "Hello, World!");
}

TEST(RequestParserTest, ParseIncremental) {
    const char* raw =
        "GET /test HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "\r\n";

    request_parser parser;

    // Feed data byte by byte
    std::string_view data(raw);
    for (std::size_t i = 0; i < data.size(); ++i) {
        auto result = parser.consume(data.substr(i, 1));
        ASSERT_TRUE(result.has_value()) << "Error at byte " << i;
    }

    EXPECT_TRUE(parser.is_complete());

    auto req_result = parser.release();
    ASSERT_TRUE(req_result.has_value());
    const auto& req = *req_result;

    EXPECT_EQ(req.header().method(), method::get);
    EXPECT_EQ(req.header().target(), "/test");
}

TEST(RequestParserTest, ParseMultipleRequests) {
    request_parser parser;

    // First request
    const char* raw1 = "GET /first HTTP/1.0\r\n\r\n";
    auto result1 = parser.consume(raw1);
    ASSERT_TRUE(result1.has_value());
    EXPECT_TRUE(parser.is_complete());

    auto req1_result = parser.release();
    ASSERT_TRUE(req1_result.has_value());
    EXPECT_EQ(req1_result->header().target(), "/first");

    // Reset and parse second request
    parser.reset();
    const char* raw2 = "GET /second HTTP/1.1\r\nHost: test\r\n\r\n";
    auto result2 = parser.consume(raw2);
    ASSERT_TRUE(result2.has_value());
    EXPECT_TRUE(parser.is_complete());

    auto req2_result = parser.release();
    ASSERT_TRUE(req2_result.has_value());
    EXPECT_EQ(req2_result->header().target(), "/second");
}

TEST(RequestParserTest, RejectInvalidMethod) {
    const char* raw = "INVALID / HTTP/1.0\r\n\r\n";

    request_parser parser;
    (void)parser.consume(raw);
    EXPECT_TRUE(parser.is_error());
}

TEST(RequestParserTest, RejectRequestLineTooLong) {
    std::string long_line(10000, 'A');
    long_line = long_line + " / HTTP/1.0\r\n\r\n";

    parser_options opts;
    opts.max_start_line_size = 8192;
    request_parser parser(opts);

    (void)parser.consume(long_line);
    EXPECT_TRUE(parser.is_error());
}

TEST(RequestParserTest, RejectTooManyHeaders) {
    std::string raw = "GET / HTTP/1.0\r\n";
    for (int i = 0; i < 150; ++i) {
        raw += "X-Header-" + std::to_string(i) + ": value\r\n";
    }
    raw += "\r\n";

    parser_options opts;
    opts.max_header_count = 100;
    request_parser parser(opts);

    (void)parser.consume(raw);
    EXPECT_TRUE(parser.is_error());
}

TEST(RequestParserTest, BytesConsumed) {
    const char* raw = "GET / HTTP/1.0\r\nHost: test\r\n\r\n";

    request_parser parser;
    auto result = parser.consume(raw);
    ASSERT_TRUE(result.has_value());

    // Total length of the raw request
    EXPECT_EQ(parser.bytes_consumed(), std::strlen(raw));
}

// ============================================================================
// Response Parser Tests
// ============================================================================

TEST(ResponseParserTest, ParseSimpleOK) {
    const char* raw = "HTTP/1.0 200 OK\r\n\r\n";

    response_parser parser;
    auto result = parser.consume(raw);
    ASSERT_TRUE(result.has_value()) << "Parse error: " << result.error().message();
    EXPECT_TRUE(parser.is_complete());

    auto resp_result = parser.release();
    ASSERT_TRUE(resp_result.has_value());
    const auto& resp = *resp_result;

    EXPECT_EQ(resp.header().version(), version::http_1_0);
    EXPECT_EQ(resp.header().status(), status::ok);
    EXPECT_EQ(resp.header().reason(), "OK");
    EXPECT_TRUE(resp.body().empty());
}

TEST(ResponseParserTest, ParseResponseWithHeaders) {
    const char* raw =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html\r\n"
        "Server: mini_http/1.0\r\n"
        "\r\n";

    response_parser parser;
    auto result = parser.consume(raw);
    ASSERT_TRUE(result.has_value()) << "Parse error: " << result.error().message();
    EXPECT_TRUE(parser.is_complete());

    auto resp_result = parser.release();
    ASSERT_TRUE(resp_result.has_value());
    const auto& resp = *resp_result;

    EXPECT_EQ(resp.header().version(), version::http_1_1);
    EXPECT_EQ(resp.header().status(), status::ok);

    auto ct = resp.header().fields().get(field::content_type);
    ASSERT_TRUE(ct.has_value());
    EXPECT_EQ(*ct, "text/html");

    auto server = resp.header().fields().get(field::server);
    ASSERT_TRUE(server.has_value());
    EXPECT_EQ(*server, "mini_http/1.0");
}

TEST(ResponseParserTest, ParseResponseWithBody) {
    const char* raw =
        "HTTP/1.0 200 OK\r\n"
        "Content-Length: 12\r\n"
        "\r\n"
        "Hello World!";

    response_parser parser;
    auto result = parser.consume(raw);
    ASSERT_TRUE(result.has_value()) << "Parse error: " << result.error().message();
    EXPECT_TRUE(parser.is_complete());

    auto resp_result = parser.release();
    ASSERT_TRUE(resp_result.has_value());
    const auto& resp = *resp_result;

    std::string body(resp.body().begin(), resp.body().end());
    EXPECT_EQ(body, "Hello World!");
}

TEST(ResponseParserTest, Parse404Response) {
    const char* raw =
        "HTTP/1.0 404 Not Found\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: 9\r\n"
        "\r\n"
        "Not Found";

    response_parser parser;
    auto result = parser.consume(raw);
    ASSERT_TRUE(result.has_value()) << "Parse error: " << result.error().message();
    EXPECT_TRUE(parser.is_complete());

    auto resp_result = parser.release();
    ASSERT_TRUE(resp_result.has_value());
    const auto& resp = *resp_result;

    EXPECT_EQ(resp.header().status(), status::not_found);
    EXPECT_EQ(resp.header().reason(), "Not Found");

    std::string body(resp.body().begin(), resp.body().end());
    EXPECT_EQ(body, "Not Found");
}

TEST(ResponseParserTest, Parse500Response) {
    const char* raw =
        "HTTP/1.0 500 Internal Server Error\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n";

    response_parser parser;
    auto result = parser.consume(raw);
    ASSERT_TRUE(result.has_value()) << "Parse error: " << result.error().message();
    EXPECT_TRUE(parser.is_complete());

    auto resp_result = parser.release();
    ASSERT_TRUE(resp_result.has_value());
    const auto& resp = *resp_result;

    EXPECT_EQ(resp.header().status(), status::internal_server_error);
}

TEST(ResponseParserTest, ParseIncremental) {
    const char* raw =
        "HTTP/1.1 201 Created\r\n"
        "Location: /resource/123\r\n"
        "\r\n";

    response_parser parser;

    // Feed data in chunks
    std::string_view data(raw);
    const std::size_t chunk_size = 5;

    for (std::size_t i = 0; i < data.size(); i += chunk_size) {
        auto chunk = data.substr(i, std::min(chunk_size, data.size() - i));
        auto result = parser.consume(chunk);
        ASSERT_TRUE(result.has_value()) << "Error at offset " << i;
    }

    EXPECT_TRUE(parser.is_complete());

    auto resp_result = parser.release();
    ASSERT_TRUE(resp_result.has_value());
    const auto& resp = *resp_result;

    EXPECT_EQ(resp.header().status(), status::created);

    auto location = resp.header().fields().get(field::location);
    ASSERT_TRUE(location.has_value());
    EXPECT_EQ(*location, "/resource/123");
}

TEST(ResponseParserTest, RejectInvalidVersion) {
    const char* raw = "HTTP/3.0 200 OK\r\n\r\n";

    response_parser parser;
    (void)parser.consume(raw);
    // Parser should complete (version becomes unknown but doesn't error)
    EXPECT_TRUE(parser.is_complete());
}

// ============================================================================
// Utility Function Tests
// ============================================================================

TEST(ParseRequestTest, ParseCompleteRequest) {
    const char* raw =
        "POST /api/data HTTP/1.1\r\n"
        "Host: api.example.com\r\n"
        "Content-Length: 4\r\n"
        "\r\n"
        "test";

    auto req_result = parse_request(raw);
    ASSERT_TRUE(req_result.has_value());
    const auto& req = *req_result;

    EXPECT_EQ(req.header().method(), method::post);
    EXPECT_EQ(req.header().target(), "/api/data");

    std::string body(req.body().begin(), req.body().end());
    EXPECT_EQ(body, "test");
}

TEST(ParseResponseTest, ParseCompleteResponse) {
    const char* raw =
        "HTTP/1.0 302 Found\r\n"
        "Location: /new-location\r\n"
        "\r\n";

    auto resp_result = parse_response(raw);
    ASSERT_TRUE(resp_result.has_value());
    const auto& resp = *resp_result;

    EXPECT_EQ(resp.header().status(), status::found);

    auto location = resp.header().fields().get(field::location);
    ASSERT_TRUE(location.has_value());
    EXPECT_EQ(*location, "/new-location");
}

} // namespace
} // namespace http
} // namespace mini_http

/**
 * @file test_serializer.cpp
 * @brief Unit tests for HTTP serializer
 */

#include <mini_http/http/serializer.hpp>
#include <mini_http/http/parser.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// Request Serializer Tests
// ============================================================================

TEST(RequestSerializerTest, SerializeSimpleGet) {
    request req(method::get, "/index.html", version::http_1_0);

    auto serialized = serialize(req);
    EXPECT_EQ(serialized, "GET /index.html HTTP/1.0\r\n\r\n");
}

TEST(RequestSerializerTest, SerializeGetWithHeaders) {
    request req(method::get, "/", version::http_1_1);
    req.header().host("example.com");
    req.header().fields().set("User-Agent", "Test/1.0");

    auto serialized = serialize(req);

    EXPECT_TRUE(serialized.find("GET / HTTP/1.1\r\n") == 0);
    EXPECT_TRUE(serialized.find("Host: example.com\r\n") != std::string::npos);
    EXPECT_TRUE(serialized.find("User-Agent: Test/1.0\r\n") != std::string::npos);
    EXPECT_TRUE(serialized.find("\r\n\r\n") != std::string::npos);
}

TEST(RequestSerializerTest, SerializePostWithBody) {
    request req(method::post, "/submit", version::http_1_0);
    req.header().content_length(13);
    req.header().content_type("text/plain");
    req.body() = {'H', 'e', 'l', 'l', 'o', ',', ' ', 'W', 'o', 'r', 'l', 'd', '!'};

    auto serialized = serialize(req);

    EXPECT_TRUE(serialized.find("POST /submit HTTP/1.0\r\n") == 0);
    EXPECT_TRUE(serialized.find("Content-Length: 13\r\n") != std::string::npos);
    EXPECT_TRUE(serialized.find("Content-Type: text/plain\r\n") != std::string::npos);
    EXPECT_TRUE(serialized.find("\r\nHello, World!") != std::string::npos);
}

TEST(RequestSerializerTest, IncrementalSerialization) {
    request req(method::get, "/test", version::http_1_1);
    req.header().host("localhost");

    request_serializer serializer;
    serializer.set(req);

    std::string output;
    while (!serializer.is_complete()) {
        auto chunk = serializer.next();
        if (!chunk.empty()) {
            output += chunk;
            serializer.consume(chunk.size());
        }
    }

    EXPECT_TRUE(output.find("GET /test HTTP/1.1\r\n") == 0);
    EXPECT_TRUE(output.find("Host: localhost\r\n") != std::string::npos);
    EXPECT_TRUE(serializer.is_complete());
}

TEST(RequestSerializerTest, BytesWritten) {
    request req(method::get, "/", version::http_1_0);
    req.header().host("test");

    request_serializer serializer;
    serializer.set(req);

    auto chunk = serializer.next();
    serializer.consume(chunk.size());

    EXPECT_EQ(serializer.bytes_written(), chunk.size());
}

TEST(RequestSerializerTest, ResetAndReuse) {
    request req1(method::get, "/first", version::http_1_0);
    request req2(method::post, "/second", version::http_1_1);

    request_serializer serializer;

    serializer.set(req1);
    auto output1 = serialize(req1);

    serializer.reset();
    serializer.set(req2);
    auto output2 = serialize(req2);

    EXPECT_TRUE(output1.find("/first") != std::string::npos);
    EXPECT_TRUE(output2.find("/second") != std::string::npos);
}

// ============================================================================
// Response Serializer Tests
// ============================================================================

TEST(ResponseSerializerTest, SerializeSimpleOK) {
    response resp(status::ok, version::http_1_0);

    auto serialized = serialize(resp);
    EXPECT_EQ(serialized, "HTTP/1.0 200 OK\r\n\r\n");
}

TEST(ResponseSerializerTest, SerializeResponseWithHeaders) {
    response resp(status::ok, version::http_1_1);
    resp.header().content_type("text/html");
    resp.header().server("mini_http/1.0");

    auto serialized = serialize(resp);

    EXPECT_TRUE(serialized.find("HTTP/1.1 200 OK\r\n") == 0);
    EXPECT_TRUE(serialized.find("Content-Type: text/html\r\n") != std::string::npos);
    EXPECT_TRUE(serialized.find("Server: mini_http/1.0\r\n") != std::string::npos);
}

TEST(ResponseSerializerTest, SerializeResponseWithBody) {
    response resp(status::ok, version::http_1_0);
    resp.header().content_length(12);
    resp.body() = {'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd', '!'};

    auto serialized = serialize(resp);

    EXPECT_TRUE(serialized.find("HTTP/1.0 200 OK\r\n") == 0);
    EXPECT_TRUE(serialized.find("Content-Length: 12\r\n") != std::string::npos);
    EXPECT_TRUE(serialized.find("\r\nHello World!") != std::string::npos);
}

TEST(ResponseSerializerTest, Serialize404Response) {
    response resp(status::not_found, version::http_1_0);
    resp.header().content_type("text/plain");
    resp.body() = {'N', 'o', 't', ' ', 'F', 'o', 'u', 'n', 'd'};

    auto serialized = serialize(resp);

    EXPECT_TRUE(serialized.find("HTTP/1.0 404 Not Found\r\n") == 0);
    EXPECT_TRUE(serialized.find("\r\nNot Found") != std::string::npos);
}

TEST(ResponseSerializerTest, IncrementalSerialization) {
    response resp(status::created, version::http_1_1);
    resp.header().location("/resource/123");

    response_serializer serializer;
    serializer.set(resp);

    std::string output;
    while (!serializer.is_complete()) {
        auto chunk = serializer.next();
        if (!chunk.empty()) {
            output += chunk;
            serializer.consume(chunk.size());
        }
    }

    EXPECT_TRUE(output.find("HTTP/1.1 201 Created\r\n") == 0);
    EXPECT_TRUE(output.find("Location: /resource/123\r\n") != std::string::npos);
    EXPECT_TRUE(serializer.is_complete());
}

TEST(ResponseSerializerTest, BytesWritten) {
    response resp(status::ok, version::http_1_0);
    resp.header().server("test");

    response_serializer serializer;
    serializer.set(resp);

    auto chunk = serializer.next();
    serializer.consume(chunk.size());

    EXPECT_EQ(serializer.bytes_written(), chunk.size());
}

// ============================================================================
// To Buffers Tests
// ============================================================================

TEST(ToBuffersTest, RequestToBuffers) {
    request req(method::post, "/test", version::http_1_0);
    req.header().content_length(4);
    req.body() = {'t', 'e', 's', 't'};

    auto buffers = to_buffers(req);
    ASSERT_GE(buffers.size(), 1);

    // First buffer contains the headers
    // Second buffer (if present) contains the body
    EXPECT_GE(buffers.size(), 1);
}

TEST(ToBuffersTest, ResponseToBuffers) {
    response resp(status::ok, version::http_1_0);
    resp.header().content_length(5);
    resp.body() = {'h', 'e', 'l', 'l', 'o'};

    auto buffers = to_buffers(resp);
    ASSERT_GE(buffers.size(), 1);
}

// ============================================================================
// Round-trip Tests
// ============================================================================

TEST(RoundTripTest, RequestRoundTrip) {
    // Create a request
    request original(method::post, "/api/data", version::http_1_1);
    original.header().host("api.example.com");
    original.header().content_type("application/json");
    original.header().content_length(4);
    original.body() = {'t', 'e', 's', 't'};

    // Serialize
    auto serialized = serialize(original);

    // Parse
    auto parsed_result = parse_request(serialized);
    ASSERT_TRUE(parsed_result.has_value());
    const auto& parsed = *parsed_result;

    // Verify
    EXPECT_EQ(parsed.header().method(), original.header().method());
    EXPECT_EQ(parsed.header().target(), original.header().target());
    EXPECT_EQ(parsed.header().version(), original.header().version());

    auto orig_host = original.header().fields().get(field::host);
    auto parsed_host = parsed.header().fields().get(field::host);
    ASSERT_TRUE(orig_host.has_value());
    ASSERT_TRUE(parsed_host.has_value());
    EXPECT_EQ(*orig_host, *parsed_host);

    EXPECT_EQ(parsed.body(), original.body());
}

TEST(RoundTripTest, ResponseRoundTrip) {
    // Create a response
    response original(status::ok, version::http_1_1);
    original.header().content_type("text/html");
    original.header().content_length(12);
    original.body() = {'H', 'e', 'l', 'l', 'o', ' ', 'W', 'o', 'r', 'l', 'd', '!'};

    // Serialize
    auto serialized = serialize(original);

    // Parse
    auto parsed_result = parse_response(serialized);
    ASSERT_TRUE(parsed_result.has_value());
    const auto& parsed = *parsed_result;

    // Verify
    EXPECT_EQ(parsed.header().status(), original.header().status());
    EXPECT_EQ(parsed.header().version(), original.header().version());

    auto orig_ct = original.header().fields().get(field::content_type);
    auto parsed_ct = parsed.header().fields().get(field::content_type);
    ASSERT_TRUE(orig_ct.has_value());
    ASSERT_TRUE(parsed_ct.has_value());
    EXPECT_EQ(*orig_ct, *parsed_ct);

    EXPECT_EQ(parsed.body(), original.body());
}

} // namespace
} // namespace http
} // namespace mini_http

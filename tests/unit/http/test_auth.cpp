/**
 * @file test_auth.cpp
 * @brief Unit tests for HTTP authentication (Basic Auth + Base64)
 */

#include <mini_http/http/auth.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// Base64 Encoding Tests
// ============================================================================

TEST(Base64Test, EncodeEmpty) {
    EXPECT_EQ(base64_encode(""), "");
}

TEST(Base64Test, EncodeSingleChar) {
    // "A" -> "QQ=="
    EXPECT_EQ(base64_encode("A"), "QQ==");
}

TEST(Base64Test, EncodeTwoChars) {
    // "AB" -> "QUI="
    EXPECT_EQ(base64_encode("AB"), "QUI=");
}

TEST(Base64Test, EncodeThreeChars) {
    // "ABC" -> "QUJD"
    EXPECT_EQ(base64_encode("ABC"), "QUJD");
}

TEST(Base64Test, EncodeHelloWorld) {
    // "Hello, World!" -> "SGVsbG8sIFdvcmxkIQ=="
    EXPECT_EQ(base64_encode("Hello, World!"), "SGVsbG8sIFdvcmxkIQ==");
}

TEST(Base64Test, EncodeBinaryData) {
    // Test with simple binary data
    const unsigned char data[] = {0x00, 0x10, 0x20};
    std::string encoded = base64_encode(data, sizeof(data));
    EXPECT_EQ(encoded, "ABAg");

    // Test with single byte
    const unsigned char single[] = {0x41};  // 'A'
    EXPECT_EQ(base64_encode(single, 1), "QQ==");
}

TEST(Base64Test, EncodeVariousStrings) {
    struct TestCase {
        std::string input;
        std::string expected;
    };

    std::vector<TestCase> cases = {
        {"f", "Zg=="},
        {"fo", "Zm8="},
        {"foo", "Zm9v"},
        {"foob", "Zm9vYg=="},
        {"fooba", "Zm9vYmE="},
        {"foobar", "Zm9vYmFy"},
        {"user:pass", "dXNlcjpwYXNz"},
        {"admin:secret123", "YWRtaW46c2VjcmV0MTIz"},
    };

    for (const auto& tc : cases) {
        EXPECT_EQ(base64_encode(tc.input), tc.expected) << "Failed for: " << tc.input;
    }
}

// ============================================================================
// Base64 Decoding Tests
// ============================================================================

TEST(Base64Test, DecodeEmpty) {
    // Empty string is valid and decodes to empty
    auto result = try_base64_decode("");
    EXPECT_TRUE(result.has_value());
    EXPECT_EQ(*result, "");
}

TEST(Base64Test, DecodeWithPadding) {
    // "QQ==" -> "A"
    auto result = base64_decode("QQ==");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "A");

    // "QUI=" -> "AB"
    result = base64_decode("QUI=");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "AB");

    // "QUJD" -> "ABC"
    result = base64_decode("QUJD");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "ABC");
}

TEST(Base64Test, DecodeHelloWorld) {
    auto result = base64_decode("SGVsbG8sIFdvcmxkIQ==");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "Hello, World!");
}

TEST(Base64Test, DecodeWithWhitespace) {
    // Whitespace should be ignored
    auto result = base64_decode("SGVs bG8s IFdv cmxk IQ==");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "Hello, World!");
}

TEST(Base64Test, DecodeInvalidLength) {
    // Invalid length (not multiple of 4)
    auto result = base64_decode("ABC");
    EXPECT_FALSE(result.has_value());
}

TEST(Base64Test, DecodeInvalidChars) {
    // Invalid characters
    auto result = base64_decode("AB!!");  // '!' is not valid Base64
    EXPECT_FALSE(result.has_value());
}

TEST(Base64Test, DecodeInvalidPadding) {
    // Padding in wrong position
    auto result = base64_decode("A=B=");
    EXPECT_FALSE(result.has_value());
}

TEST(Base64Test, DecodeVariousStrings) {
    struct TestCase {
        std::string encoded;
        std::string expected;
    };

    std::vector<TestCase> cases = {
        {"Zg==", "f"},
        {"Zm8=", "fo"},
        {"Zm9v", "foo"},
        {"Zm9vYg==", "foob"},
        {"Zm9vYmE=", "fooba"},
        {"Zm9vYmFy", "foobar"},
        {"dXNlcjpwYXNz", "user:pass"},
        {"YWRtaW46c2VjcmV0MTIz", "admin:secret123"},
    };

    for (const auto& tc : cases) {
        auto result = base64_decode(tc.encoded);
        ASSERT_TRUE(result.has_value()) << "Failed to decode: " << tc.encoded;
        EXPECT_EQ(*result, tc.expected) << "Mismatch for: " << tc.encoded;
    }
}

// ============================================================================
// Base64 Round-Trip Tests
// ============================================================================

TEST(Base64Test, RoundTrip) {
    std::vector<std::string> test_strings = {
        "",
        "a",
        "ab",
        "abc",
        "Hello, World!",
        "user:password",
        "The quick brown fox jumps over the lazy dog",
    };

    for (const auto& original : test_strings) {
        std::string encoded = base64_encode(original);
        auto decoded = try_base64_decode(encoded);

        ASSERT_TRUE(decoded.has_value()) << "Failed to decode: " << encoded;
        EXPECT_EQ(*decoded, original) << "Round-trip failed for: " << original;
    }
}

TEST(Base64Test, IsValidBase64) {
    EXPECT_TRUE(is_valid_base64(""));
    EXPECT_TRUE(is_valid_base64("QQ=="));
    EXPECT_TRUE(is_valid_base64("QUJD"));
    EXPECT_TRUE(is_valid_base64("SGVsbG8sIFdvcmxkIQ=="));

    EXPECT_FALSE(is_valid_base64("ABC"));   // Invalid length
    EXPECT_FALSE(is_valid_base64("AB!!"));  // Invalid chars
}

// ============================================================================
// Authorization Header Parsing Tests
// ============================================================================

TEST(AuthSchemeTest, ParseNone) {
    EXPECT_EQ(parse_auth_scheme(""), auth_scheme::none);
    EXPECT_EQ(parse_auth_scheme("   "), auth_scheme::none);
}

TEST(AuthSchemeTest, ParseBasic) {
    EXPECT_EQ(parse_auth_scheme("Basic abc123"), auth_scheme::basic);
    EXPECT_EQ(parse_auth_scheme("basic abc123"), auth_scheme::basic);  // Case insensitive
    EXPECT_EQ(parse_auth_scheme("BASIC abc123"), auth_scheme::basic);
    EXPECT_EQ(parse_auth_scheme("  Basic abc123  "), auth_scheme::basic);
}

TEST(AuthSchemeTest, ParseBearer) {
    EXPECT_EQ(parse_auth_scheme("Bearer token123"), auth_scheme::bearer);
    EXPECT_EQ(parse_auth_scheme("bearer token123"), auth_scheme::bearer);
    EXPECT_EQ(parse_auth_scheme("BEARER token123"), auth_scheme::bearer);
}

TEST(AuthSchemeTest, ParseDigest) {
    EXPECT_EQ(parse_auth_scheme("Digest username=\"user\""), auth_scheme::digest);
    EXPECT_EQ(parse_auth_scheme("digest username=\"user\""), auth_scheme::digest);
}

TEST(AuthSchemeTest, ParseUnknown) {
    EXPECT_EQ(parse_auth_scheme("CustomScheme data"), auth_scheme::other);
    EXPECT_EQ(parse_auth_scheme("NTLM data"), auth_scheme::other);
}

// ============================================================================
// Basic Auth Parsing Tests
// ============================================================================

TEST(BasicAuthTest, ParseValid) {
    // "user:pass" -> "dXNlcjpwYXNz"
    auto result = parse_basic_auth("Basic dXNlcjpwYXNz");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->username, "user");
    EXPECT_EQ(result->password, "pass");
}

TEST(BasicAuthTest, ParseWithWhitespace) {
    auto result = parse_basic_auth("  Basic   dXNlcjpwYXNz  ");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->username, "user");
    EXPECT_EQ(result->password, "pass");
}

TEST(BasicAuthTest, ParseCaseInsensitive) {
    auto result = parse_basic_auth("BASIC dXNlcjpwYXNz");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->username, "user");
    EXPECT_EQ(result->password, "pass");
}

TEST(BasicAuthTest, ParseComplexCredentials) {
    // "admin:p@ssw0rd!" -> "YWRtaW46cEBzc3cwcmQh"
    auto result = parse_basic_auth("Basic YWRtaW46cEBzc3cwcmQh");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->username, "admin");
    EXPECT_EQ(result->password, "p@ssw0rd!");
}

TEST(BasicAuthTest, ParseEmptyPassword) {
    // "user:" -> "dXNlcjo="
    auto result = parse_basic_auth("Basic dXNlcjo=");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->username, "user");
    EXPECT_EQ(result->password, "");
}

TEST(BasicAuthTest, ParseWithColonInPassword) {
    // "user:pass:word" -> "dXNlcjpwYXNzOndvcmQ="
    auto result = parse_basic_auth("Basic dXNlcjpwYXNzOndvcmQ=");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->username, "user");
    EXPECT_EQ(result->password, "pass:word");
}

TEST(BasicAuthTest, ParseInvalidNoColon) {
    // "userpass" (no colon) -> "dXNlcnBhc3M="
    auto result = parse_basic_auth("Basic dXNlcnBhc3M=");
    EXPECT_FALSE(result.has_value());
}

TEST(BasicAuthTest, ParseInvalidWrongScheme) {
    auto result = parse_basic_auth("Bearer dXNlcjpwYXNz");
    EXPECT_FALSE(result.has_value());
}

TEST(BasicAuthTest, ParseInvalidBase64) {
    auto result = parse_basic_auth("Basic invalid!!!base64");
    EXPECT_FALSE(result.has_value());
}

TEST(BasicAuthTest, ParseInvalidEmpty) {
    auto result = parse_basic_auth("");
    EXPECT_FALSE(result.has_value());

    result = parse_basic_auth("Basic ");
    EXPECT_FALSE(result.has_value());
}

TEST(BasicAuthTest, ParseThrow) {
    EXPECT_NO_THROW(parse_basic_auth_throw("Basic dXNlcjpwYXNz"));
    EXPECT_THROW(parse_basic_auth_throw(""), std::runtime_error);
    EXPECT_THROW(parse_basic_auth_throw("Bearer token"), std::runtime_error);
}

// ============================================================================
// Basic Auth Generation Tests
// ============================================================================

TEST(BasicAuthTest, MakeBasicAuth) {
    std::string auth = make_basic_auth("user", "pass");
    EXPECT_EQ(auth, "Basic dXNlcjpwYXNz");

    auth = make_basic_auth("admin", "secret123");
    EXPECT_EQ(auth, "Basic YWRtaW46c2VjcmV0MTIz");
}

TEST(BasicAuthTest, MakeBasicAuthFromCredentials) {
    basic_credentials creds{"user", "pass"};
    std::string auth = make_basic_auth(creds);
    EXPECT_EQ(auth, "Basic dXNlcjpwYXNz");
}

TEST(BasicAuthTest, MakeAndParse) {
    // Generate and parse should round-trip
    std::string username = "testuser";
    std::string password = "testpass123!@#";

    std::string auth_header = make_basic_auth(username, password);
    auto creds = parse_basic_auth(auth_header);

    ASSERT_TRUE(creds.has_value());
    EXPECT_EQ(creds->username, username);
    EXPECT_EQ(creds->password, password);
}

// ============================================================================
// WWW-Authenticate Header Tests
// ============================================================================

TEST(WWWAuthenticateTest, MakeBasic) {
    std::string header = make_www_authenticate_basic("MyRealm");
    EXPECT_EQ(header, "Basic realm=\"MyRealm\", charset=\"UTF-8\"");
}

TEST(WWWAuthenticateTest, MakeBasicCustomRealm) {
    auth_challenge challenge = auth_challenge::basic("Secure Area");
    std::string header = make_www_authenticate(challenge);
    EXPECT_EQ(header, "Basic realm=\"Secure Area\", charset=\"UTF-8\"");
}

TEST(WWWAuthenticateTest, MakeWithQuotesInRealm) {
    auth_challenge challenge = auth_challenge::basic("Realm \"with\" quotes");
    std::string header = make_www_authenticate(challenge);
    EXPECT_EQ(header, "Basic realm=\"Realm \\\"with\\\" quotes\", charset=\"UTF-8\"");
}

// ============================================================================
// Bearer Token Tests
// ============================================================================

TEST(BearerTokenTest, ExtractValid) {
    auto token = extract_bearer_token("Bearer mytoken123");
    ASSERT_TRUE(token.has_value());
    EXPECT_EQ(*token, "mytoken123");
}

TEST(BearerTokenTest, ExtractCaseInsensitive) {
    auto token = extract_bearer_token("bearer mytoken123");
    ASSERT_TRUE(token.has_value());
    EXPECT_EQ(*token, "mytoken123");

    token = extract_bearer_token("BEARER mytoken123");
    ASSERT_TRUE(token.has_value());
    EXPECT_EQ(*token, "mytoken123");
}

TEST(BearerTokenTest, ExtractWithWhitespace) {
    auto token = extract_bearer_token("  Bearer   mytoken123  ");
    ASSERT_TRUE(token.has_value());
    EXPECT_EQ(*token, "mytoken123");
}

TEST(BearerTokenTest, ExtractInvalidNotBearer) {
    auto token = extract_bearer_token("Basic dXNlcjpwYXNz");
    EXPECT_FALSE(token.has_value());
}

TEST(BearerTokenTest, ExtractInvalidEmptyToken) {
    auto token = extract_bearer_token("Bearer ");
    EXPECT_FALSE(token.has_value());

    token = extract_bearer_token("Bearer");
    EXPECT_FALSE(token.has_value());
}

// ============================================================================
// Credentials Structure Tests
// ============================================================================

TEST(BasicCredentialsTest, Empty) {
    basic_credentials creds;
    EXPECT_TRUE(creds.empty());

    creds.username = "user";
    EXPECT_FALSE(creds.empty());
    EXPECT_TRUE(creds.valid());
}

TEST(BasicCredentialsTest, Valid) {
    basic_credentials creds;
    EXPECT_FALSE(creds.valid());  // Empty username

    creds.username = "user";
    EXPECT_TRUE(creds.valid());

    creds.password = "pass";
    EXPECT_TRUE(creds.valid());
}

TEST(BasicCredentialsTest, ToString) {
    basic_credentials creds{"user", "pass"};
    EXPECT_EQ(creds.to_string(), "user:pass");
}

TEST(BasicCredentialsTest, Equality) {
    basic_credentials c1{"user", "pass"};
    basic_credentials c2{"user", "pass"};
    basic_credentials c3{"user", "other"};
    basic_credentials c4{"other", "pass"};

    EXPECT_TRUE(c1 == c2);
    EXPECT_FALSE(c1 == c3);
    EXPECT_FALSE(c1 == c4);
    EXPECT_TRUE(c1 != c3);
}

// ============================================================================
// Utility Function Tests
// ============================================================================

TEST(AuthUtilsTest, NeedsAuthentication) {
    EXPECT_TRUE(needs_authentication(401));
    EXPECT_FALSE(needs_authentication(200));
    EXPECT_FALSE(needs_authentication(403));
    EXPECT_FALSE(needs_authentication(404));
}

TEST(AuthUtilsTest, QuoteValue) {
    EXPECT_EQ(quote_auth_value("simple"), "simple");
    EXPECT_EQ(quote_auth_value("with space"), "with space");
    EXPECT_EQ(quote_auth_value("with\"quote"), "with\\\"quote");
    EXPECT_EQ(quote_auth_value("with\\backslash"), "with\\\\backslash");
}

TEST(AuthUtilsTest, UnquoteValue) {
    EXPECT_EQ(unquote_auth_value("simple"), "simple");
    EXPECT_EQ(unquote_auth_value("\"quoted\""), "quoted");
    EXPECT_EQ(unquote_auth_value("\"with\\\"quote\""), "with\"quote");
    EXPECT_EQ(unquote_auth_value("\"with\\\\backslash\""), "with\\backslash");
}

} // namespace
} // namespace http
} // namespace mini_http

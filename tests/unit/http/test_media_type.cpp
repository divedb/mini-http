/**
 * @file test_media_type.cpp
 * @brief Unit tests for MIME media type parsing and handling
 */

#include <mini_http/http/media_type.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// Basic Parsing Tests
// ============================================================================

TEST(MediaTypeTest, ParseSimpleType) {
    auto result = media_type::parse("text/html");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->type(), "text");
    EXPECT_EQ(result->subtype(), "html");
    EXPECT_EQ(result->type_and_subtype(), "text/html");
}

TEST(MediaTypeTest, ParseWithParameters) {
    auto result = media_type::parse("text/html; charset=utf-8");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->type(), "text");
    EXPECT_EQ(result->subtype(), "html");

    auto charset = result->parameter("charset");
    ASSERT_TRUE(charset.has_value());
    EXPECT_EQ(*charset, "utf-8");
}

TEST(MediaTypeTest, ParseWithMultipleParameters) {
    auto result = media_type::parse("text/html; charset=utf-8; lang=en");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->charset(), "utf-8");
    EXPECT_EQ(*result->parameter("lang"), "en");
}

TEST(MediaTypeTest, ParseWithQuotedValue) {
    auto result = media_type::parse("text/html; charset=\"utf-8\"");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->charset(), "utf-8");
}

TEST(MediaTypeTest, ParseWithWhitespace) {
    auto result = media_type::parse("  text/html  ;  charset=utf-8  ");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->type(), "text");
    EXPECT_EQ(result->subtype(), "html");
    EXPECT_EQ(result->charset(), "utf-8");
}

TEST(MediaTypeTest, ParseCaseInsensitive) {
    // Types and subtypes should be normalized to lowercase
    auto result = media_type::parse("TEXT/HTML");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->type(), "text");
    EXPECT_EQ(result->subtype(), "html");
}

TEST(MediaTypeTest, ParseInvalid) {
    EXPECT_FALSE(media_type::try_parse("").has_value());
    EXPECT_FALSE(media_type::try_parse("text").has_value());
    EXPECT_FALSE(media_type::try_parse("/html").has_value());
    EXPECT_FALSE(media_type::try_parse("text/").has_value());
}

// ============================================================================
// Factory Function Tests
// ============================================================================

TEST(MediaTypeTest, FactoryFunctions) {
    auto html = media_type::text_html();
    EXPECT_EQ(html.type(), "text");
    EXPECT_EQ(html.subtype(), "html");

    auto plain = media_type::text_plain();
    EXPECT_EQ(plain.type(), "text");
    EXPECT_EQ(plain.subtype(), "plain");

    auto json = media_type::application_json();
    EXPECT_EQ(json.type(), "application");
    EXPECT_EQ(json.subtype(), "json");

    auto xml = media_type::application_xml();
    EXPECT_EQ(xml.type(), "application");
    EXPECT_EQ(xml.subtype(), "xml");

    auto form = media_type::form_urlencoded();
    EXPECT_EQ(form.type(), "application");
    EXPECT_EQ(form.subtype(), "x-www-form-urlencoded");

    auto multipart = media_type::multipart_form_data();
    EXPECT_EQ(multipart.type(), "multipart");
    EXPECT_EQ(multipart.subtype(), "form-data");
}

// ============================================================================
// Parameter Tests
// ============================================================================

TEST(MediaTypeTest, ParameterCaseInsensitive) {
    auto mt = media_type::parse("text/html; CharSet=UTF-8");
    ASSERT_TRUE(mt.has_value());

    // Parameter names are case-insensitive (but values preserve case)
    EXPECT_EQ(mt->parameter("charset"), "UTF-8");
    EXPECT_EQ(mt->parameter("CHARSET"), "UTF-8");
    EXPECT_EQ(mt->parameter("CharSet"), "UTF-8");
}

TEST(MediaTypeTest, SetParameter) {
    auto mt = media_type::text_html();
    mt.set_parameter("charset", "iso-8859-1");

    EXPECT_EQ(mt.parameter("charset"), "iso-8859-1");
}

TEST(MediaTypeTest, RemoveParameter) {
    auto mt = media_type::parse("text/html; charset=utf-8");
    ASSERT_TRUE(mt.has_value());

    EXPECT_TRUE(mt->has_parameter("charset"));
    EXPECT_TRUE(mt->remove_parameter("charset"));
    EXPECT_FALSE(mt->has_parameter("charset"));
    EXPECT_FALSE(mt->remove_parameter("nonexistent"));
}

// ============================================================================
// Charset Tests
// ============================================================================

TEST(MediaTypeTest, CharsetDefault) {
    auto mt = media_type::text_html();
    EXPECT_EQ(mt.charset(), "utf-8");  // Default
    EXPECT_EQ(mt.charset("iso-8859-1"), "iso-8859-1");  // Custom default
}

TEST(MediaTypeTest, SetCharset) {
    auto mt = media_type::text_html();
    mt.set_charset("iso-8859-1");

    EXPECT_EQ(mt.charset(), "iso-8859-1");
}

// ============================================================================
// Boundary Tests
// ============================================================================

TEST(MediaTypeTest, Boundary) {
    auto mt = media_type::parse("multipart/form-data; boundary=----WebKitFormBoundary");
    ASSERT_TRUE(mt.has_value());

    EXPECT_EQ(mt->boundary(), "----WebKitFormBoundary");
}

TEST(MediaTypeTest, SetBoundary) {
    auto mt = media_type::multipart_form_data();
    mt.set_boundary("----Boundary123");

    EXPECT_EQ(mt.boundary(), "----Boundary123");
}

// ============================================================================
// Type Checking Tests
// ============================================================================

TEST(MediaTypeTest, IsText) {
    EXPECT_TRUE(media_type::text_html().is_text());
    EXPECT_TRUE(media_type::text_plain().is_text());
    EXPECT_FALSE(media_type::application_json().is_text());
}

TEST(MediaTypeTest, IsApplication) {
    EXPECT_TRUE(media_type::application_json().is_application());
    EXPECT_TRUE(media_type::application_xml().is_application());
    EXPECT_FALSE(media_type::text_html().is_application());
}

TEST(MediaTypeTest, IsMultipart) {
    EXPECT_TRUE(media_type::multipart_form_data().is_multipart());
    EXPECT_FALSE(media_type::text_html().is_multipart());
}

TEST(MediaTypeTest, IsHtml) {
    EXPECT_TRUE(media_type::text_html().is_html());
    EXPECT_FALSE(media_type::text_plain().is_html());
    EXPECT_FALSE(media_type::application_json().is_html());
}

TEST(MediaTypeTest, IsJson) {
    EXPECT_TRUE(media_type::application_json().is_json());
    EXPECT_FALSE(media_type::text_html().is_json());
}

TEST(MediaTypeTest, IsXml) {
    EXPECT_TRUE(media_type::application_xml().is_xml());

    auto text_xml = media_type::parse("text/xml");
    ASSERT_TRUE(text_xml.has_value());
    EXPECT_TRUE(text_xml->is_xml());

    EXPECT_FALSE(media_type::text_html().is_xml());
}

TEST(MediaTypeTest, IsFormUrlencoded) {
    EXPECT_TRUE(media_type::form_urlencoded().is_form_urlencoded());
    EXPECT_FALSE(media_type::text_html().is_form_urlencoded());
}

TEST(MediaTypeTest, IsMultipartFormData) {
    EXPECT_TRUE(media_type::multipart_form_data().is_multipart_form_data());
    EXPECT_FALSE(media_type::text_html().is_multipart_form_data());
}

// ============================================================================
// Pattern Matching Tests
// ============================================================================

TEST(MediaTypeTest, MatchesExact) {
    auto mt = media_type::text_html();

    EXPECT_TRUE(mt.matches("text/html"));
    EXPECT_FALSE(mt.matches("text/plain"));
    EXPECT_FALSE(mt.matches("application/html"));
}

TEST(MediaTypeTest, MatchesWildcardType) {
    auto mt = media_type::text_html();

    EXPECT_TRUE(mt.matches("*/*"));
    EXPECT_TRUE(mt.matches("text/*"));
    EXPECT_FALSE(mt.matches("application/*"));
}

TEST(MediaTypeTest, MatchesWildcardSubtype) {
    auto json = media_type::application_json();
    EXPECT_TRUE(json.matches("application/*"));

    auto xml = media_type::application_xml();
    EXPECT_TRUE(xml.matches("application/*"));
}

TEST(MediaTypeTest, MatchesCaseInsensitive) {
    auto mt = media_type::text_html();

    EXPECT_TRUE(mt.matches("TEXT/HTML"));
    EXPECT_TRUE(mt.matches("Text/Html"));
}

// ============================================================================
// To String Tests
// ============================================================================

TEST(MediaTypeTest, ToStringSimple) {
    auto mt = media_type::text_html();
    EXPECT_EQ(mt.to_string(), "text/html");
}

TEST(MediaTypeTest, ToStringWithParameters) {
    auto mt = media_type::text_html();
    mt.set_charset("utf-8");

    std::string str = mt.to_string();
    EXPECT_TRUE(str.find("text/html") != std::string::npos);
    EXPECT_TRUE(str.find("charset=\"utf-8\"") != std::string::npos);
}

TEST(MediaTypeTest, RoundTrip) {
    std::vector<std::string> types = {
        "text/html",
        "application/json",
        "application/x-www-form-urlencoded",
        "multipart/form-data; boundary=----Boundary",
        "text/html; charset=utf-8",
    };

    for (const auto& original : types) {
        auto parsed = media_type::parse(original);
        ASSERT_TRUE(parsed.has_value()) << "Failed to parse: " << original;

        // For simple types, check exact round-trip
        if (original.find(';') == std::string::npos) {
            EXPECT_EQ(parsed->to_string(), original) << "Round-trip failed for: " << original;
        }
    }
}

// ============================================================================
// Comparison Tests
// ============================================================================

TEST(MediaTypeTest, Equality) {
    auto mt1 = media_type::text_html();
    auto mt2 = media_type::text_html();

    EXPECT_TRUE(mt1 == mt2);
    EXPECT_FALSE(mt1 != mt2);
}

TEST(MediaTypeTest, EqualityWithParameters) {
    auto mt1 = media_type::parse("text/html; charset=utf-8");
    auto mt2 = media_type::parse("text/html; charset=utf-8");

    ASSERT_TRUE(mt1.has_value());
    ASSERT_TRUE(mt2.has_value());
    EXPECT_TRUE(*mt1 == *mt2);
}

TEST(MediaTypeTest, InequalityDifferentType) {
    auto mt1 = media_type::text_html();
    auto mt2 = media_type::text_plain();

    EXPECT_TRUE(mt1 != mt2);
    EXPECT_FALSE(mt1 == mt2);
}

TEST(MediaTypeTest, InequalityDifferentSubtype) {
    auto mt1 = media_type::application_json();
    auto mt2 = media_type::application_xml();

    EXPECT_TRUE(mt1 != mt2);
}

// ============================================================================
// Utility Function Tests
// ============================================================================

TEST(ContentTypeUtilsTest, ExtractCharset) {
    EXPECT_EQ(extract_charset("text/html; charset=utf-8"), "utf-8");
    EXPECT_EQ(extract_charset("text/html; charset=\"iso-8859-1\""), "iso-8859-1");
    EXPECT_EQ(extract_charset("text/html"), "utf-8");  // Default
    EXPECT_EQ(extract_charset("text/html", "ascii"), "ascii");  // Custom default
}

TEST(ContentTypeUtilsTest, ExtractMimeType) {
    EXPECT_EQ(extract_mime_type("text/html; charset=utf-8"), "text/html");
    EXPECT_EQ(extract_mime_type("application/json"), "application/json");
    EXPECT_EQ(extract_mime_type(""), "");
}

TEST(ContentTypeUtilsTest, ContentTypeMatches) {
    EXPECT_TRUE(content_type_matches("text/html; charset=utf-8", "text/html"));
    EXPECT_TRUE(content_type_matches("application/json", "application/*"));
    EXPECT_TRUE(content_type_matches("image/png", "*/*"));
    EXPECT_FALSE(content_type_matches("text/html", "application/json"));
}

// ============================================================================
// MIME Type from Extension Tests
// ============================================================================

TEST(MimeTypeMappingTest, TextTypes) {
    EXPECT_EQ(mime_type_from_extension(".html"), "text/html");
    EXPECT_EQ(mime_type_from_extension("html"), "text/html");  // Without dot
    EXPECT_EQ(mime_type_from_extension(".htm"), "text/html");
    EXPECT_EQ(mime_type_from_extension(".css"), "text/css");
    EXPECT_EQ(mime_type_from_extension(".js"), "application/javascript");
    EXPECT_EQ(mime_type_from_extension(".json"), "application/json");
    EXPECT_EQ(mime_type_from_extension(".xml"), "application/xml");
    EXPECT_EQ(mime_type_from_extension(".txt"), "text/plain");
}

TEST(MimeTypeMappingTest, ImageTypes) {
    EXPECT_EQ(mime_type_from_extension(".jpg"), "image/jpeg");
    EXPECT_EQ(mime_type_from_extension(".jpeg"), "image/jpeg");
    EXPECT_EQ(mime_type_from_extension(".png"), "image/png");
    EXPECT_EQ(mime_type_from_extension(".gif"), "image/gif");
    EXPECT_EQ(mime_type_from_extension(".svg"), "image/svg+xml");
    EXPECT_EQ(mime_type_from_extension(".webp"), "image/webp");
    EXPECT_EQ(mime_type_from_extension(".ico"), "image/x-icon");
}

TEST(MimeTypeMappingTest, ApplicationTypes) {
    EXPECT_EQ(mime_type_from_extension(".pdf"), "application/pdf");
    EXPECT_EQ(mime_type_from_extension(".zip"), "application/zip");
    EXPECT_EQ(mime_type_from_extension(".gz"), "application/gzip");
}

TEST(MimeTypeMappingTest, UnknownType) {
    EXPECT_EQ(mime_type_from_extension(".xyz"), "application/octet-stream");
    EXPECT_EQ(mime_type_from_extension(".unknown"), "application/octet-stream");
}

TEST(MimeTypeMappingTest, ExtensionFromMimeType) {
    // Note: text/html has multiple extensions (.htm, .html), returns first found
    auto html_ext = extension_from_mime_type("text/html");
    EXPECT_TRUE(html_ext == ".html" || html_ext == ".htm");

    EXPECT_EQ(extension_from_mime_type("application/json"), ".json");
    EXPECT_EQ(extension_from_mime_type("image/png"), ".png");
    EXPECT_EQ(extension_from_mime_type("application/octet-stream"), ".bin");
    EXPECT_EQ(extension_from_mime_type("unknown/type"), "");
}

TEST(MimeTypeMappingTest, ExtensionFromMimeTypeWithParams) {
    // Note: text/html has multiple extensions, returns first found
    auto html_ext = extension_from_mime_type("text/html; charset=utf-8");
    EXPECT_TRUE(html_ext == ".html" || html_ext == ".htm");
}

// ============================================================================
// Case-Insensitive Comparator Tests
// ============================================================================

TEST(CaseInsensitiveLessTest, BasicComparison) {
    case_insensitive_less cmp;

    EXPECT_TRUE(cmp("a", "b"));
    EXPECT_TRUE(cmp("A", "b"));
    EXPECT_TRUE(cmp("a", "B"));

    EXPECT_FALSE(cmp("a", "a"));
    EXPECT_FALSE(cmp("A", "a"));
    EXPECT_FALSE(cmp("a", "A"));
}

} // namespace
} // namespace http
} // namespace mini_http

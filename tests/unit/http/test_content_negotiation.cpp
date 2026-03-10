/**
 * @file test_content_negotiation.cpp
 * @brief Unit tests for HTTP Content Negotiation
 */

#include <mini_http/http/content_negotiation.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// qvalue Tests
// ============================================================================

TEST(QValueTest, DefaultConstructor) {
    qvalue q;
    EXPECT_EQ(q.value(), 1000);  // Default is 1.0
    EXPECT_FLOAT_EQ(q.to_float(), 1.0f);
    EXPECT_TRUE(q.acceptable());
}

TEST(QValueTest, FromFloat) {
    qvalue q1(0.8f);
    EXPECT_EQ(q1.value(), 800);
    EXPECT_FLOAT_EQ(q1.to_float(), 0.8f);

    qvalue q2(0.0f);
    EXPECT_EQ(q2.value(), 0);
    EXPECT_FALSE(q2.acceptable());

    qvalue q3(1.0f);
    EXPECT_EQ(q3.value(), 1000);
}

TEST(QValueTest, FromInt) {
    qvalue q1(1);
    EXPECT_EQ(q1.value(), 1000);

    qvalue q2(0);
    EXPECT_EQ(q2.value(), 0);
}

TEST(QValueTest, Parse) {
    auto q1 = qvalue::try_parse("1");
    ASSERT_TRUE(q1.has_value());
    EXPECT_EQ(q1->value(), 1000);

    auto q2 = qvalue::try_parse("0.8");
    ASSERT_TRUE(q2.has_value());
    EXPECT_EQ(q2->value(), 800);

    auto q3 = qvalue::try_parse("0.123");
    ASSERT_TRUE(q3.has_value());
    EXPECT_EQ(q3->value(), 123);

    auto q4 = qvalue::try_parse("0");
    ASSERT_TRUE(q4.has_value());
    EXPECT_EQ(q4->value(), 0);
}

TEST(QValueTest, ParseInvalid) {
    EXPECT_FALSE(qvalue::try_parse("2.0").has_value());    // > 1
    EXPECT_FALSE(qvalue::try_parse("-0.1").has_value());   // < 0
    EXPECT_FALSE(qvalue::try_parse("abc").has_value());    // Not a number
}

TEST(QValueTest, Comparison) {
    qvalue q1(0.8f);
    qvalue q2(0.5f);
    qvalue q3(0.8f);

    EXPECT_TRUE(q1 > q2);
    EXPECT_TRUE(q1 >= q2);
    EXPECT_TRUE(q2 < q1);
    EXPECT_TRUE(q2 <= q1);
    EXPECT_TRUE(q1 == q3);
    EXPECT_TRUE(q1 >= q3);
    EXPECT_TRUE(q1 <= q3);
}

TEST(QValueTest, ToString) {
    EXPECT_EQ(qvalue(1.0f).to_string(), "1");
    EXPECT_EQ(qvalue(0.0f).to_string(), "0");
    EXPECT_EQ(qvalue(0.8f).to_string(), "0.8");
    EXPECT_EQ(qvalue(0.85f).to_string(), "0.85");
    EXPECT_EQ(qvalue(0.123f).to_string(), "0.123");
}

// ============================================================================
// media_range Tests
// ============================================================================

TEST(MediaRangeTest, ParseSimple) {
    auto mr = media_range::try_parse("text/html");
    ASSERT_TRUE(mr.has_value());

    EXPECT_EQ(mr->type(), "text");
    EXPECT_EQ(mr->subtype(), "html");
    EXPECT_EQ(mr->q().value(), 1000);
}

TEST(MediaRangeTest, ParseWithQuality) {
    auto mr = media_range::try_parse("text/html;q=0.8");
    ASSERT_TRUE(mr.has_value());

    EXPECT_EQ(mr->type(), "text");
    EXPECT_EQ(mr->subtype(), "html");
    EXPECT_EQ(mr->q().value(), 800);
}

TEST(MediaRangeTest, ParseWithParameters) {
    auto mr = media_range::try_parse("text/html;q=0.8;level=1");
    ASSERT_TRUE(mr.has_value());

    EXPECT_EQ(mr->type(), "text");
    EXPECT_EQ(mr->subtype(), "html");
    EXPECT_EQ(mr->q().value(), 800);
    EXPECT_EQ(mr->param("level"), "1");
}

TEST(MediaRangeTest, ParseWildcard) {
    auto mr1 = media_range::try_parse("*/*");
    ASSERT_TRUE(mr1.has_value());
    EXPECT_TRUE(mr1->is_wildcard());
    EXPECT_EQ(mr1->specificity(), 0);

    auto mr2 = media_range::try_parse("text/*");
    ASSERT_TRUE(mr2.has_value());
    EXPECT_TRUE(mr2->is_subtype_wildcard());  // type/* means subtype is wildcard
    EXPECT_EQ(mr2->specificity(), 1);

    auto mr3 = media_range::try_parse("*/html");
    ASSERT_TRUE(mr3.has_value());
    EXPECT_TRUE(mr3->is_type_wildcard());  // */subtype means type is wildcard
    EXPECT_EQ(mr3->specificity(), 1);
}

TEST(MediaRangeTest, Specificity) {
    auto mr1 = media_range::try_parse("*/*");
    auto mr2 = media_range::try_parse("text/*");
    auto mr3 = media_range::try_parse("text/html");
    auto mr4 = media_range::try_parse("text/html;level=1");

    EXPECT_LT(mr1->specificity(), mr2->specificity());
    EXPECT_LT(mr2->specificity(), mr3->specificity());
    EXPECT_LT(mr3->specificity(), mr4->specificity());
}

TEST(MediaRangeTest, Matches) {
    auto mr1 = media_range::try_parse("text/html");
    EXPECT_TRUE(mr1->matches("text", "html"));
    EXPECT_FALSE(mr1->matches("text", "plain"));
    EXPECT_FALSE(mr1->matches("application", "html"));

    auto mr2 = media_range::try_parse("*/*");
    EXPECT_TRUE(mr2->matches("text", "html"));
    EXPECT_TRUE(mr2->matches("application", "json"));

    auto mr3 = media_range::try_parse("text/*");
    EXPECT_TRUE(mr3->matches("text", "html"));
    EXPECT_TRUE(mr3->matches("text", "plain"));
    EXPECT_FALSE(mr3->matches("application", "json"));
}

TEST(MediaRangeTest, MatchesContentType) {
    auto mr = media_range::try_parse("text/html");
    EXPECT_TRUE(mr->matches("text/html"));
    EXPECT_TRUE(mr->matches("text/html; charset=utf-8"));
    EXPECT_FALSE(mr->matches("text/plain"));
}

// ============================================================================
// accept_header Tests
// ============================================================================

TEST(AcceptHeaderTest, ParseSimple) {
    auto accept = accept_header::try_parse("text/html");
    ASSERT_TRUE(accept.has_value());
    EXPECT_EQ(accept->size(), 1);
    EXPECT_TRUE(accept->accepts("text/html"));
    EXPECT_FALSE(accept->accepts("application/json"));
}

TEST(AcceptHeaderTest, ParseMultiple) {
    auto accept = accept_header::try_parse("text/html, application/json, text/plain");
    ASSERT_TRUE(accept.has_value());
    EXPECT_EQ(accept->size(), 3);

    EXPECT_TRUE(accept->accepts("text/html"));
    EXPECT_TRUE(accept->accepts("application/json"));
    EXPECT_TRUE(accept->accepts("text/plain"));
}

TEST(AcceptHeaderTest, ParseWithQuality) {
    auto accept = accept_header::try_parse("text/html;q=0.8, application/json;q=0.9, text/plain");
    ASSERT_TRUE(accept.has_value());

    EXPECT_EQ(accept->quality("text/plain").value(), 1000);
    EXPECT_EQ(accept->quality("application/json").value(), 900);
    EXPECT_EQ(accept->quality("text/html").value(), 800);
}

TEST(AcceptHeaderTest, ParseWithWildcard) {
    auto accept = accept_header::try_parse("text/html, */*;q=0.5");
    ASSERT_TRUE(accept.has_value());

    EXPECT_EQ(accept->quality("text/html").value(), 1000);
    EXPECT_EQ(accept->quality("application/json").value(), 500);  // Via wildcard
    EXPECT_EQ(accept->quality("image/png").value(), 500);         // Via wildcard
}

TEST(AcceptHeaderTest, BestMatch) {
    auto accept = accept_header::try_parse("text/html;q=0.8, application/json;q=0.9");
    ASSERT_TRUE(accept.has_value());

    std::vector<std::string> available = {"text/plain", "text/html", "application/json"};
    std::string best = accept->best_match(available);
    EXPECT_EQ(best, "application/json");  // Highest quality
}

TEST(AcceptHeaderTest, Empty) {
    auto accept = accept_header::try_parse("");
    ASSERT_TRUE(accept.has_value());
    // Empty Accept header means accept anything
}

TEST(AcceptHeaderTest, Any) {
    auto accept = accept_header::any();
    EXPECT_TRUE(accept.accepts("text/html"));
    EXPECT_TRUE(accept.accepts("application/json"));
}

// ============================================================================
// encoding_range Tests
// ============================================================================

TEST(EncodingRangeTest, ParseSimple) {
    auto er = encoding_range::try_parse("gzip");
    ASSERT_TRUE(er.has_value());
    EXPECT_EQ(er->encoding(), "gzip");
    EXPECT_EQ(er->q().value(), 1000);
    EXPECT_FALSE(er->is_identity());
    EXPECT_FALSE(er->is_wildcard());
}

TEST(EncodingRangeTest, ParseWithQuality) {
    auto er = encoding_range::try_parse("gzip;q=0.8");
    ASSERT_TRUE(er.has_value());
    EXPECT_EQ(er->encoding(), "gzip");
    EXPECT_EQ(er->q().value(), 800);
}

TEST(EncodingRangeTest, Identity) {
    auto er = encoding_range::try_parse("identity");
    ASSERT_TRUE(er.has_value());
    EXPECT_TRUE(er->is_identity());
}

TEST(EncodingRangeTest, Wildcard) {
    auto er = encoding_range::try_parse("*");
    ASSERT_TRUE(er.has_value());
    EXPECT_TRUE(er->is_wildcard());
}

// ============================================================================
// accept_encoding Tests
// ============================================================================

TEST(AcceptEncodingTest, ParseSimple) {
    auto ae = accept_encoding::try_parse("gzip, deflate");
    ASSERT_TRUE(ae.has_value());

    EXPECT_TRUE(ae->accepts("gzip"));
    EXPECT_TRUE(ae->accepts("deflate"));
    EXPECT_FALSE(ae->accepts("br"));
}

TEST(AcceptEncodingTest, ParseWithQuality) {
    auto ae = accept_encoding::try_parse("gzip, deflate;q=0.8, br;q=0.5");
    ASSERT_TRUE(ae.has_value());

    EXPECT_EQ(ae->quality("gzip").value(), 1000);
    EXPECT_EQ(ae->quality("deflate").value(), 800);
    EXPECT_EQ(ae->quality("br").value(), 500);
}

TEST(AcceptEncodingTest, ParseWithWildcard) {
    auto ae = accept_encoding::try_parse("gzip, *;q=0.1");
    ASSERT_TRUE(ae.has_value());

    EXPECT_EQ(ae->quality("gzip").value(), 1000);
    EXPECT_EQ(ae->quality("br").value(), 100);  // Via wildcard
}

TEST(AcceptEncodingTest, DefaultAcceptsIdentity) {
    accept_encoding ae;  // Default constructor
    EXPECT_TRUE(ae.accepts("identity"));
}

TEST(AcceptEncodingTest, BestEncoding) {
    auto ae = accept_encoding::try_parse("br;q=0.9, gzip;q=0.8");
    ASSERT_TRUE(ae.has_value());

    std::vector<std::string> available = {"gzip", "deflate", "br"};
    std::string best = ae->best_encoding(available);
    EXPECT_EQ(best, "br");
}

// ============================================================================
// language_range Tests
// ============================================================================

TEST(LanguageRangeTest, ParseSimple) {
    auto lr = language_range::try_parse("en-US");
    ASSERT_TRUE(lr.has_value());
    EXPECT_EQ(lr->language(), "en-us");  // Lowercased
    EXPECT_EQ(lr->q().value(), 1000);
}

TEST(LanguageRangeTest, ParseWithQuality) {
    auto lr = language_range::try_parse("en-US;q=0.8");
    ASSERT_TRUE(lr.has_value());
    EXPECT_EQ(lr->language(), "en-us");
    EXPECT_EQ(lr->q().value(), 800);
}

TEST(LanguageRangeTest, Wildcard) {
    auto lr = language_range::try_parse("*");
    ASSERT_TRUE(lr.has_value());
    EXPECT_TRUE(lr->is_wildcard());
    EXPECT_TRUE(lr->matches("en-US"));
    EXPECT_TRUE(lr->matches("zh-CN"));
}

TEST(LanguageRangeTest, Matches) {
    auto lr = language_range::try_parse("en");

    EXPECT_TRUE(lr->matches("en"));       // Exact match
    EXPECT_TRUE(lr->matches("en-US"));    // Prefix match
    EXPECT_TRUE(lr->matches("en-GB"));    // Prefix match
    EXPECT_FALSE(lr->matches("fr"));      // No match
    EXPECT_FALSE(lr->matches("fr-EN"));   // No match
}

TEST(LanguageRangeTest, Specificity) {
    auto lr1 = language_range::try_parse("*");
    auto lr2 = language_range::try_parse("en");
    auto lr3 = language_range::try_parse("en-US");

    EXPECT_LT(lr1->specificity(), lr2->specificity());
    EXPECT_LT(lr2->specificity(), lr3->specificity());
}

// ============================================================================
// accept_language Tests
// ============================================================================

TEST(AcceptLanguageTest, ParseSimple) {
    auto al = accept_language::try_parse("en-US, zh-CN");
    ASSERT_TRUE(al.has_value());

    EXPECT_TRUE(al->accepts("en-US"));
    EXPECT_TRUE(al->accepts("zh-CN"));
    EXPECT_FALSE(al->accepts("fr-FR"));
}

TEST(AcceptLanguageTest, ParseWithQuality) {
    auto al = accept_language::try_parse("en-US;q=0.9, zh-CN;q=0.8, en");
    ASSERT_TRUE(al.has_value());

    // "en" matches "en" (q=1.0) - exact match
    EXPECT_EQ(al->quality("en").value(), 1000);
    // "en-US" matches "en" (q=1.0) via prefix - this is the highest q
    // Note: RFC says to use the highest quality value among all matches
    EXPECT_EQ(al->quality("en-US").value(), 1000);
    // "zh-CN" matches exactly (q=0.8)
    EXPECT_EQ(al->quality("zh-CN").value(), 800);
    // "en-GB" matches "en" (q=1.0) via prefix
    EXPECT_EQ(al->quality("en-GB").value(), 1000);
}

TEST(AcceptLanguageTest, PrefixMatch) {
    auto al = accept_language::try_parse("en;q=0.8, en-US");
    ASSERT_TRUE(al.has_value());

    // en-US exact match should have higher priority than en prefix match
    EXPECT_EQ(al->quality("en-US").value(), 1000);
    // en-GB matches via "en" prefix
    EXPECT_EQ(al->quality("en-GB").value(), 800);
}

TEST(AcceptLanguageTest, BestLanguage) {
    auto al = accept_language::try_parse("en-US;q=0.9, zh-CN;q=0.8");
    ASSERT_TRUE(al.has_value());

    std::vector<std::string> available = {"zh-CN", "en-US", "fr-FR"};
    std::string best = al->best_language(available);
    EXPECT_EQ(best, "en-US");
}

// ============================================================================
// charset_range Tests
// ============================================================================

TEST(CharsetRangeTest, ParseSimple) {
    auto cr = charset_range::try_parse("utf-8");
    ASSERT_TRUE(cr.has_value());
    EXPECT_EQ(cr->charset(), "utf-8");
    EXPECT_EQ(cr->q().value(), 1000);
    EXPECT_FALSE(cr->is_wildcard());
}

TEST(CharsetRangeTest, ParseWithQuality) {
    auto cr = charset_range::try_parse("iso-8859-1;q=0.5");
    ASSERT_TRUE(cr.has_value());
    EXPECT_EQ(cr->charset(), "iso-8859-1");
    EXPECT_EQ(cr->q().value(), 500);
}

TEST(CharsetRangeTest, Wildcard) {
    auto cr = charset_range::try_parse("*");
    ASSERT_TRUE(cr.has_value());
    EXPECT_TRUE(cr->is_wildcard());
}

// ============================================================================
// accept_charset Tests
// ============================================================================

TEST(AcceptCharsetTest, ParseSimple) {
    auto ac = accept_charset::try_parse("utf-8, iso-8859-1");
    ASSERT_TRUE(ac.has_value());

    EXPECT_TRUE(ac->accepts("utf-8"));
    EXPECT_TRUE(ac->accepts("iso-8859-1"));
    EXPECT_FALSE(ac->accepts("shift-jis"));
}

TEST(AcceptCharsetTest, ParseWithQuality) {
    auto ac = accept_charset::try_parse("utf-8, iso-8859-1;q=0.5");
    ASSERT_TRUE(ac.has_value());

    EXPECT_EQ(ac->quality("utf-8").value(), 1000);
    EXPECT_EQ(ac->quality("iso-8859-1").value(), 500);
}

TEST(AcceptCharsetTest, ParseWithWildcard) {
    auto ac = accept_charset::try_parse("utf-8, *;q=0.1");
    ASSERT_TRUE(ac.has_value());

    EXPECT_EQ(ac->quality("utf-8").value(), 1000);
    EXPECT_EQ(ac->quality("shift-jis").value(), 100);  // Via wildcard
}

TEST(AcceptCharsetTest, DefaultAcceptsUtf8) {
    accept_charset ac;  // Default constructor
    EXPECT_TRUE(ac.accepts("utf-8"));
}

TEST(AcceptCharsetTest, BestCharset) {
    auto ac = accept_charset::try_parse("utf-8;q=0.9, iso-8859-1;q=0.5");
    ASSERT_TRUE(ac.has_value());

    std::vector<std::string> available = {"iso-8859-1", "utf-8", "shift-jis"};
    std::string best = ac->best_charset(available);
    EXPECT_EQ(best, "utf-8");
}

// ============================================================================
// Utility Functions Tests
// ============================================================================

TEST(NegotiateTest, NegotiateContentType) {
    std::vector<std::string> available = {"text/html", "application/json", "text/plain"};

    std::string best1 = negotiate_content_type("text/html, application/json;q=0.9", available);
    EXPECT_EQ(best1, "text/html");

    std::string best2 = negotiate_content_type("application/json, text/html;q=0.8", available);
    EXPECT_EQ(best2, "application/json");

    std::string best3 = negotiate_content_type("image/png", available);
    EXPECT_TRUE(best3.empty());  // No match
}

TEST(NegotiateTest, NegotiateEncoding) {
    std::vector<std::string> available = {"gzip", "deflate", "br"};

    std::string best1 = negotiate_encoding("br, gzip;q=0.8", available);
    EXPECT_EQ(best1, "br");

    std::string best2 = negotiate_encoding("gzip, deflate;q=0.5", available);
    EXPECT_EQ(best2, "gzip");
}

TEST(NegotiateTest, NegotiateLanguage) {
    std::vector<std::string> available = {"en-US", "zh-CN", "fr-FR"};

    std::string best1 = negotiate_language("en-US, zh-CN;q=0.8", available);
    EXPECT_EQ(best1, "en-US");

    std::string best2 = negotiate_language("zh-CN, en-US;q=0.5", available);
    EXPECT_EQ(best2, "zh-CN");
}

TEST(NegotiateTest, NegotiateCharset) {
    std::vector<std::string> available = {"utf-8", "iso-8859-1", "shift-jis"};

    std::string best1 = negotiate_charset("utf-8, iso-8859-1;q=0.5", available);
    EXPECT_EQ(best1, "utf-8");

    std::string best2 = negotiate_charset("iso-8859-1, utf-8;q=0.8", available);
    EXPECT_EQ(best2, "iso-8859-1");
}

// ============================================================================
// Complex Scenarios Tests
// ============================================================================

TEST(ComplexTest, RealWorldAcceptHeader) {
    // Real Chrome Accept header
    auto accept = accept_header::try_parse(
        "text/html,application/xhtml+xml,application/xml;q=0.9,image/avif,image/webp,image/apng,*/*;q=0.8"
    );
    ASSERT_TRUE(accept.has_value());

    EXPECT_TRUE(accept->accepts("text/html"));
    EXPECT_TRUE(accept->accepts("application/json"));  // Via */*
    EXPECT_TRUE(accept->accepts("image/png"));         // Via */*
    EXPECT_EQ(accept->quality("text/html").value(), 1000);
    EXPECT_EQ(accept->quality("application/xml").value(), 900);
    EXPECT_EQ(accept->quality("image/png").value(), 800);
}

TEST(ComplexTest, RealWorldAcceptLanguage) {
    auto al = accept_language::try_parse("en-US,en;q=0.9,zh-CN;q=0.8,zh;q=0.7");
    ASSERT_TRUE(al.has_value());

    EXPECT_EQ(al->quality("en-US").value(), 1000);
    EXPECT_EQ(al->quality("en").value(), 900);
    EXPECT_EQ(al->quality("en-GB").value(), 900);  // Matches "en" prefix
    EXPECT_EQ(al->quality("zh-CN").value(), 800);
    EXPECT_EQ(al->quality("zh-TW").value(), 700);  // Matches "zh" prefix
}

TEST(ComplexTest, QualityZeroNotAcceptable) {
    auto accept = accept_header::try_parse("text/html;q=0, application/json");
    ASSERT_TRUE(accept.has_value());

    EXPECT_FALSE(accept->accepts("text/html"));  // q=0 means not acceptable
    EXPECT_TRUE(accept->accepts("application/json"));
}

} // namespace
} // namespace http
} // namespace mini_http

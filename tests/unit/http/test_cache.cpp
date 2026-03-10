/**
 * @file test_cache.cpp
 * @brief Unit tests for HTTP caching headers
 */

#include <mini_http/http/cache.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace http {
namespace {

// ============================================================================
// ETag Tests
// ============================================================================

TEST(ETagTest, ParseStrongETag) {
    auto result = etag::parse("\"abc123\"");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->value(), "abc123");
    EXPECT_TRUE(result->is_strong());
    EXPECT_FALSE(result->is_weak());
}

TEST(ETagTest, ParseWeakETag) {
    auto result = etag::parse("W/\"xyz789\"");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->value(), "xyz789");
    EXPECT_TRUE(result->is_weak());
    EXPECT_FALSE(result->is_strong());
}

TEST(ETagTest, ParseWithEscapedQuotes) {
    auto result = etag::parse("\"test\\\"value\"");
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->value(), "test\\\"value");
}

TEST(ETagTest, ParseInvalid) {
    EXPECT_FALSE(etag::try_parse("").has_value());
    EXPECT_FALSE(etag::try_parse("abc123").has_value());  // No quotes
    EXPECT_FALSE(etag::try_parse("\"abc123").has_value()); // No closing quote
    EXPECT_FALSE(etag::try_parse("abc123\"").has_value()); // No opening quote
}

TEST(ETagTest, FactoryFunctions) {
    auto strong = etag::strong("test");
    EXPECT_EQ(strong.value(), "test");
    EXPECT_TRUE(strong.is_strong());

    auto weak = etag::weak("test");
    EXPECT_EQ(weak.value(), "test");
    EXPECT_TRUE(weak.is_weak());
}

TEST(ETagTest, FromContent) {
    auto et1 = etag::from_content("hello world");
    auto et2 = etag::from_content("hello world");
    auto et3 = etag::from_content("different content");

    EXPECT_TRUE(et1.weak_equals(et2));
    EXPECT_FALSE(et1.weak_equals(et3));
}

TEST(ETagTest, FromFileInfo) {
    auto et = etag::from_file_info(1024, 1234567890);
    EXPECT_TRUE(et.is_weak());
    EXPECT_FALSE(et.empty());
}

TEST(ETagTest, StrongEquals) {
    etag e1("abc", etag::weakness::strong);
    etag e2("abc", etag::weakness::strong);
    etag e3("abc", etag::weakness::weak);
    etag e4("xyz", etag::weakness::strong);

    EXPECT_TRUE(e1.strong_equals(e2));
    EXPECT_FALSE(e1.strong_equals(e3)); // Weak doesn't match strong
    EXPECT_FALSE(e1.strong_equals(e4)); // Different value
}

TEST(ETagTest, WeakEquals) {
    etag e1("abc", etag::weakness::strong);
    etag e2("abc", etag::weakness::weak);
    etag e3("xyz", etag::weakness::strong);

    EXPECT_TRUE(e1.weak_equals(e2)); // Value match regardless of weakness
    EXPECT_FALSE(e1.weak_equals(e3)); // Different value
}

TEST(ETagTest, ToString) {
    etag strong("abc123");
    EXPECT_EQ(strong.to_string(), "\"abc123\"");

    etag weak("xyz789", etag::weakness::weak);
    EXPECT_EQ(weak.to_string(), "W/\"xyz789\"");
}

TEST(ETagTest, ToStringWithEscapes) {
    etag e("test\"quote");
    std::string str = e.to_string();
    EXPECT_TRUE(str.find("\\\"") != std::string::npos);
}

TEST(ETagTest, Equality) {
    etag e1("abc", etag::weakness::strong);
    etag e2("abc", etag::weakness::strong);
    etag e3("abc", etag::weakness::weak);

    EXPECT_TRUE(e1 == e2);
    EXPECT_FALSE(e1 == e3);
    EXPECT_TRUE(e1 != e3);
}

// ============================================================================
// ETag List Tests
// ============================================================================

TEST(ETagListTest, ParseSingleETag) {
    auto result = etag_list::parse("\"abc\"");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->size(), 1);
    EXPECT_FALSE(result->is_wildcard());
}

TEST(ETagListTest, ParseMultipleETags) {
    auto result = etag_list::parse("\"abc\", \"def\", W/\"ghi\"");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->size(), 3);
    EXPECT_FALSE(result->is_wildcard());
}

TEST(ETagListTest, ParseWildcard) {
    auto result = etag_list::parse("*");
    ASSERT_TRUE(result.has_value());

    EXPECT_TRUE(result->is_wildcard());
}

TEST(ETagListTest, ParseInvalid) {
    EXPECT_FALSE(etag_list::try_parse("").has_value());
    EXPECT_FALSE(etag_list::try_parse("abc").has_value());  // No quotes
    EXPECT_FALSE(etag_list::try_parse("\"abc").has_value()); // No closing quote
}

TEST(ETagListTest, MatchesWeak) {
    auto list = etag_list::parse("\"abc\", \"def\"").value();

    EXPECT_TRUE(list.matches_weak(etag("abc")));
    EXPECT_TRUE(list.matches_weak(etag("def")));
    EXPECT_FALSE(list.matches_weak(etag("xyz")));
}

TEST(ETagListTest, MatchesStrong) {
    auto list = etag_list::parse("\"abc\", \"def\"").value();

    EXPECT_TRUE(list.matches_strong(etag::strong("abc")));
    EXPECT_TRUE(list.matches_strong(etag::strong("def")));
    EXPECT_FALSE(list.matches_strong(etag::weak("abc"))); // Weak doesn't match strong
    EXPECT_FALSE(list.matches_strong(etag::strong("xyz")));
}

TEST(ETagListTest, WildcardMatchesEverything) {
    auto list = etag_list::wildcard();

    EXPECT_TRUE(list.matches_weak(etag("anything")));
    EXPECT_TRUE(list.matches_strong(etag::strong("anything")));
    EXPECT_TRUE(list.is_wildcard());
}

TEST(ETagListTest, AddAndRemove) {
    etag_list list;
    list.add(etag("abc"));
    list.add(etag("def"));

    EXPECT_EQ(list.size(), 2);
    EXPECT_TRUE(list.remove(etag("abc")));
    EXPECT_EQ(list.size(), 1);
    EXPECT_FALSE(list.remove(etag("nonexistent")));
}

TEST(ETagListTest, ToString) {
    auto list = etag_list::parse("\"abc\", W/\"def\"").value();
    std::string str = list.to_string();

    EXPECT_TRUE(str.find("\"abc\"") != std::string::npos);
    EXPECT_TRUE(str.find("W/\"def\"") != std::string::npos);
}

// ============================================================================
// Last-Modified Tests
// ============================================================================

TEST(LastModifiedTest, ParseRFC1123) {
    auto result = last_modified::parse("Wed, 21 Oct 2015 07:28:00 GMT");
    ASSERT_TRUE(result.has_value());

    std::string str = result->to_string();
    EXPECT_TRUE(str.find("Oct 2015") != std::string::npos);
}

TEST(LastModifiedTest, ParseInvalid) {
    EXPECT_FALSE(last_modified::try_parse("").has_value());
    EXPECT_FALSE(last_modified::try_parse("invalid date").has_value());
    EXPECT_FALSE(last_modified::try_parse("32 Jan 2015").has_value());
}

TEST(LastModifiedTest, Now) {
    auto lm = last_modified::now();
    EXPECT_FALSE(lm.to_string().empty());
}

TEST(LastModifiedTest, FromTimeT) {
    std::time_t t = 1445412480; // Wed, 21 Oct 2015 07:28:00 GMT
    last_modified lm(t);

    std::string str = lm.to_string();
    EXPECT_TRUE(str.find("2015") != std::string::npos);
}

TEST(LastModifiedTest, Comparison) {
    last_modified lm1(std::time_t(1000));
    last_modified lm2(std::time_t(2000));
    last_modified lm3(std::time_t(1000));

    EXPECT_TRUE(lm1 < lm2);
    EXPECT_TRUE(lm1 <= lm2);
    EXPECT_TRUE(lm2 > lm1);
    EXPECT_TRUE(lm2 >= lm1);
    EXPECT_TRUE(lm1 == lm3);
    EXPECT_TRUE(lm1 <= lm3);
    EXPECT_TRUE(lm1 >= lm3);
}

// ============================================================================
// If-Modified-Since Tests
// ============================================================================

TEST(IfModifiedSinceTest, ParseValid) {
    auto result = if_modified_since::parse("Wed, 21 Oct 2015 07:28:00 GMT");
    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(result->has_value());
}

TEST(IfModifiedSinceTest, ParseInvalid) {
    EXPECT_FALSE(if_modified_since::try_parse("").has_value());
    EXPECT_FALSE(if_modified_since::try_parse("invalid").has_value());
}

TEST(IfModifiedSinceTest, IsModified) {
    auto ims = if_modified_since::parse("Wed, 21 Oct 2015 07:28:00 GMT").value();

    // Resource modified after the IMS time
    last_modified newer(std::time_t(1445412480 + 3600));
    EXPECT_TRUE(ims.is_modified(newer));

    // Resource modified at the same time (not modified)
    last_modified same(std::time_t(1445412480));
    EXPECT_FALSE(ims.is_modified(same));

    // Resource modified before the IMS time (not modified)
    last_modified older(std::time_t(1445412480 - 3600));
    EXPECT_FALSE(ims.is_modified(older));
}

TEST(IfModifiedSinceTest, NoCondition) {
    if_modified_since ims;  // Default = no condition
    EXPECT_FALSE(ims.has_value());

    // With no condition, everything is considered modified
    last_modified lm(std::time_t(1000));
    EXPECT_TRUE(ims.is_modified(lm));
}

TEST(IfModifiedSinceTest, SetAndClear) {
    if_modified_since ims;
    EXPECT_FALSE(ims.has_value());

    ims.set_time(std::chrono::system_clock::from_time_t(1000));
    EXPECT_TRUE(ims.has_value());

    ims.clear();
    EXPECT_FALSE(ims.has_value());
}

// ============================================================================
// Cache-Control Tests
// ============================================================================

TEST(CacheControlTest, ParseNoCache) {
    auto result = cache_control::parse("no-cache");
    ASSERT_TRUE(result.has_value());

    EXPECT_TRUE(result->is_no_cache());
    EXPECT_FALSE(result->is_no_store());
}

TEST(CacheControlTest, ParseMaxAge) {
    auto result = cache_control::parse("max-age=3600");
    ASSERT_TRUE(result.has_value());

    auto max_age = result->max_age();
    ASSERT_TRUE(max_age.has_value());
    EXPECT_EQ(*max_age, 3600);
}

TEST(CacheControlTest, ParseMultipleDirectives) {
    auto result = cache_control::parse("max-age=3600, public, no-transform");
    ASSERT_TRUE(result.has_value());

    EXPECT_EQ(result->max_age(), 3600);
    EXPECT_TRUE(result->is_public());
    EXPECT_TRUE(result->is_no_transform());
}

TEST(CacheControlTest, ParseNoStore) {
    auto result = cache_control::parse("no-store, private");
    ASSERT_TRUE(result.has_value());

    EXPECT_TRUE(result->is_no_store());
    EXPECT_TRUE(result->is_private());
}

TEST(CacheControlTest, ParseEmpty) {
    auto result = cache_control::try_parse("");
    EXPECT_TRUE(result.has_value());  // Empty is valid (default cache_control)
}

TEST(CacheControlTest, FactoryFunctions) {
    auto no_cache = cache_control::no_cache();
    EXPECT_TRUE(no_cache.is_no_cache());

    auto no_store = cache_control::no_store();
    EXPECT_TRUE(no_store.is_no_store());

    auto max_age = cache_control::max_age(3600);
    EXPECT_EQ(max_age.max_age(), 3600);

    auto pub = cache_control::public_();
    EXPECT_TRUE(pub.is_public());

    auto priv = cache_control::private_();
    EXPECT_TRUE(priv.is_private());
}

TEST(CacheControlTest, Setters) {
    cache_control cc;

    cc.set_no_cache();
    EXPECT_TRUE(cc.is_no_cache());

    cc.set_max_age(7200);
    EXPECT_EQ(cc.max_age(), 7200);

    cc.set_public();
    EXPECT_TRUE(cc.is_public());

    cc.set_must_revalidate();
    EXPECT_TRUE(cc.is_must_revalidate());

    cc.set_immutable();
    EXPECT_TRUE(cc.is_immutable());
}

TEST(CacheControlTest, ToString) {
    cache_control cc;
    cc.set_max_age(3600);
    cc.set_public();

    std::string str = cc.to_string();
    EXPECT_TRUE(str.find("max-age=3600") != std::string::npos);
    EXPECT_TRUE(str.find("public") != std::string::npos);
}

TEST(CacheControlTest, Equality) {
    auto cc1 = cache_control::max_age(3600);
    auto cc2 = cache_control::max_age(3600);
    auto cc3 = cache_control::max_age(7200);

    EXPECT_TRUE(cc1 == cc2);
    EXPECT_FALSE(cc1 == cc3);
}

// ============================================================================
// Conditional Request Evaluation Tests
// ============================================================================

TEST(ConditionalTest, EvaluateIfMatch) {
    etag resource_etag = etag::strong("abc");

    // No If-Match header = always match
    EXPECT_EQ(evaluate_if_match(std::nullopt, resource_etag), condition_result::match);

    // Matching ETag
    auto list1 = etag_list::parse("\"abc\"").value();
    EXPECT_EQ(evaluate_if_match(list1, resource_etag), condition_result::match);

    // Non-matching ETag
    auto list2 = etag_list::parse("\"xyz\"").value();
    EXPECT_EQ(evaluate_if_match(list2, resource_etag), condition_result::no_match);

    // Wildcard
    auto wildcard = etag_list::wildcard();
    EXPECT_EQ(evaluate_if_match(wildcard, resource_etag), condition_result::match);
}

TEST(ConditionalTest, EvaluateIfNoneMatch) {
    etag resource_etag = etag::strong("abc");

    // No If-None-Match header = always match
    EXPECT_EQ(evaluate_if_none_match(std::nullopt, resource_etag), condition_result::match);

    // Matching ETag = not modified
    auto list1 = etag_list::parse("\"abc\"").value();
    EXPECT_EQ(evaluate_if_none_match(list1, resource_etag), condition_result::not_modified);

    // Non-matching ETag = proceed
    auto list2 = etag_list::parse("\"xyz\"").value();
    EXPECT_EQ(evaluate_if_none_match(list2, resource_etag), condition_result::match);
}

TEST(ConditionalTest, EvaluateIfModifiedSince) {
    last_modified resource_lm(std::time_t(2000));

    // No If-Modified-Since header = always match
    EXPECT_EQ(evaluate_if_modified_since(std::nullopt, resource_lm), condition_result::match);

    // Resource modified before IMS time = not modified
    auto ims1 = if_modified_since::parse("Wed, 21 Oct 2015 07:28:00 GMT").value(); // epoch ~1.4B
    EXPECT_EQ(evaluate_if_modified_since(ims1, resource_lm), condition_result::not_modified);

    // Resource modified after IMS time = match (modified)
    auto ims2 = if_modified_since::parse("Wed, 01 Jan 1970 00:00:00 GMT").value(); // epoch 0
    last_modified newer_resource(std::time_t(1000000000)); // 2001
    EXPECT_EQ(evaluate_if_modified_since(ims2, newer_resource), condition_result::match);
}

TEST(ConditionalTest, EvaluateIfUnmodifiedSince) {
    last_modified resource_lm(std::time_t(2000));

    // No If-Unmodified-Since header = always match
    EXPECT_EQ(evaluate_if_unmodified_since(std::nullopt, resource_lm), condition_result::match);

    // Resource modified before IUS time = match
    last_modified ius1(std::time_t(3000));
    EXPECT_EQ(evaluate_if_unmodified_since(ius1, resource_lm), condition_result::match);

    // Resource modified after IUS time = no match
    last_modified ius2(std::time_t(1000));
    EXPECT_EQ(evaluate_if_unmodified_since(ius2, resource_lm), condition_result::no_match);
}

// ============================================================================
// Utility Function Tests
// ============================================================================

TEST(UtilityTest, GenerateETag) {
    auto et1 = generate_etag("hello");
    auto et2 = generate_etag("hello");
    auto et3 = generate_etag("world");

    EXPECT_TRUE(et1.weak_equals(et2));
    EXPECT_FALSE(et1.weak_equals(et3));
    EXPECT_TRUE(et1.is_strong());
}

TEST(UtilityTest, GenerateWeakETag) {
    auto et = generate_weak_etag(1024, 1234567890);
    EXPECT_TRUE(et.is_weak());
    EXPECT_FALSE(et.empty());
}

} // namespace
} // namespace http
} // namespace mini_http

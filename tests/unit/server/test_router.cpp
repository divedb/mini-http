/**
 * @file test_router.cpp
 * @brief Unit tests for HTTP router
 */

#include <mini_http/server/router.hpp>

#include <gtest/gtest.h>

namespace mini_http {
namespace server {
namespace {

// ============================================================================
// Router Tests
// ============================================================================

TEST(RouterTest, SimpleGetRoute) {
    router r;
    bool called = false;

    r.get("/test", [&](std::shared_ptr<net::session>, http::request) {
        called = true;
    });

    auto match = r.match(http::method::get, "/test");
    EXPECT_TRUE(match.matched);
    EXPECT_FALSE(called);

    if (match.handler) {
        match.handler(nullptr, http::request());
    }
    EXPECT_TRUE(called);
}

TEST(RouterTest, DifferentMethods) {
    router r;
    std::string last_method;

    r.get("/api", [&](std::shared_ptr<net::session>, http::request) {
        last_method = "GET";
    });
    r.post("/api", [&](std::shared_ptr<net::session>, http::request) {
        last_method = "POST";
    });
    r.put("/api", [&](std::shared_ptr<net::session>, http::request) {
        last_method = "PUT";
    });
    r.del("/api", [&](std::shared_ptr<net::session>, http::request) {
        last_method = "DELETE";
    });

    auto match_get = r.match(http::method::get, "/api");
    EXPECT_TRUE(match_get.matched);
    match_get.handler(nullptr, http::request());
    EXPECT_EQ(last_method, "GET");

    auto match_post = r.match(http::method::post, "/api");
    EXPECT_TRUE(match_post.matched);
    match_post.handler(nullptr, http::request());
    EXPECT_EQ(last_method, "POST");

    auto match_put = r.match(http::method::put, "/api");
    EXPECT_TRUE(match_put.matched);
    match_put.handler(nullptr, http::request());
    EXPECT_EQ(last_method, "PUT");

    auto match_del = r.match(http::method::del, "/api");
    EXPECT_TRUE(match_del.matched);
    match_del.handler(nullptr, http::request());
    EXPECT_EQ(last_method, "DELETE");
}

TEST(RouterTest, PathParameters) {
    router r;
    std::map<std::string, std::string> captured_params;

    r.get("/users/:id", [&](std::shared_ptr<net::session>, http::request) {
        // Handler doesn't need params for this test
    });

    auto match = r.match(http::method::get, "/users/123");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.params["id"], "123");
}

TEST(RouterTest, MultiplePathParameters) {
    router r;

    r.get("/users/:userId/posts/:postId", [&](std::shared_ptr<net::session>, http::request) {
    });

    auto match = r.match(http::method::get, "/users/42/posts/100");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.params["userId"], "42");
    EXPECT_EQ(match.params["postId"], "100");
}

TEST(RouterTest, NoMatch) {
    router r;

    r.get("/exists", [&](std::shared_ptr<net::session>, http::request) {
    });

    auto match = r.match(http::method::get, "/notexists");
    EXPECT_FALSE(match.matched);

    match = r.match(http::method::post, "/exists");
    EXPECT_FALSE(match.matched);
}

TEST(RouterTest, NotFoundHandler) {
    router r;
    bool not_found_called = false;

    r.set_not_found_handler([&](std::shared_ptr<net::session>, http::request) {
        not_found_called = true;
    });

    r.get("/exists", [&](std::shared_ptr<net::session>, http::request) {
    });

    // Simulate handling a non-matching request
    auto match = r.match(http::method::get, "/notexists");
    EXPECT_FALSE(match.matched);

    // The not_found_handler should be called by handle()
    // But for unit test, we can call it directly
    auto handler = r.get_not_found_handler();
    ASSERT_TRUE(handler);
    handler(nullptr, http::request());
    EXPECT_TRUE(not_found_called);
}

TEST(RouterTest, HasRoute) {
    router r;

    r.get("/test", [&](std::shared_ptr<net::session>, http::request) {
    });

    EXPECT_TRUE(r.has_route(http::method::get, "/test"));
    EXPECT_FALSE(r.has_route(http::method::post, "/test"));
    EXPECT_FALSE(r.has_route(http::method::get, "/other"));
}

TEST(RouterTest, ChainedRegistration) {
    router r;
    int get_count = 0;
    int post_count = 0;

    r.get("/api", [&](std::shared_ptr<net::session>, http::request) { get_count++; })
     .post("/api", [&](std::shared_ptr<net::session>, http::request) { post_count++; });

    auto match_get = r.match(http::method::get, "/api");
    auto match_post = r.match(http::method::post, "/api");

    EXPECT_TRUE(match_get.matched);
    EXPECT_TRUE(match_post.matched);

    match_get.handler(nullptr, http::request());
    match_post.handler(nullptr, http::request());

    EXPECT_EQ(get_count, 1);
    EXPECT_EQ(post_count, 1);
}

TEST(RouterTest, TrailingSlash) {
    router r;

    r.get("/test", [&](std::shared_ptr<net::session>, http::request) {
    });

    // These should be treated differently (exact match)
    auto match1 = r.match(http::method::get, "/test");
    auto match2 = r.match(http::method::get, "/test/");

    EXPECT_TRUE(match1.matched);
    EXPECT_FALSE(match2.matched);  // Trailing slash makes it different
}

TEST(RouterTest, NestedPath) {
    router r;

    r.get("/api/v1/users", [&](std::shared_ptr<net::session>, http::request) {
    });
    r.get("/api/v2/users", [&](std::shared_ptr<net::session>, http::request) {
    });

    auto match1 = r.match(http::method::get, "/api/v1/users");
    auto match2 = r.match(http::method::get, "/api/v2/users");

    EXPECT_TRUE(match1.matched);
    EXPECT_TRUE(match2.matched);
}

TEST(RouterTest, SpecialCharactersInPath) {
    router r;

    r.get("/files/test.json", [&](std::shared_ptr<net::session>, http::request) {
    });

    auto match = r.match(http::method::get, "/files/test.json");
    EXPECT_TRUE(match.matched);
}

// ============================================================================
// Route Parameter Helper Tests
// ============================================================================

TEST(RouteParamsTest, GetParam) {
    std::map<std::string, std::string> params;
    params["id"] = "123";
    params["name"] = "test";

    EXPECT_EQ(get_param(params, "id"), "123");
    EXPECT_EQ(get_param(params, "name"), "test");
    EXPECT_EQ(get_param(params, "missing"), "");
    EXPECT_EQ(get_param(params, "missing", "default"), "default");
}

} // namespace
} // namespace server
} // namespace mini_http

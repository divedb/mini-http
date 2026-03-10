/**
 * @file main.cpp
 * @brief Hello World HTTP server example for mini_http
 *
 * This example demonstrates a simple HTTP server that responds with
 * "Hello, World!" to any request.
 */

#include <mini_http/mini_http.hpp>

#include <iostream>
#include <csignal>
#include <memory>

namespace {

// Global io_context for signal handling
std::weak_ptr<asio::io_context> g_ioc;

void signal_handler(int) {
    if (auto ioc = g_ioc.lock()) {
        ioc->stop();
    }
}

} // anonymous namespace

int main(int argc, char* argv[]) {
    try {
        // Default port
        unsigned short port = 8080;
        if (argc > 1) {
            port = static_cast<unsigned short>(std::stoi(argv[1]));
        }

        std::cout << "mini_http version: " << mini_http::version::string << "\n";
        std::cout << "Starting HTTP server on port " << port << "...\n";

        // Create io_context
        auto ioc = std::make_shared<asio::io_context>();
        g_ioc = ioc;

        // Setup signal handler for graceful shutdown
        std::signal(SIGINT, signal_handler);
        std::signal(SIGTERM, signal_handler);

        // Create server
        mini_http::server::server server(*ioc);
        server.bind(port);

        // Setup routes
        server.get("/", [](std::shared_ptr<mini_http::net::session> sess, mini_http::http::request) {
            std::string body = R"(<!DOCTYPE html>
<html>
<head><title>Hello from mini_http</title></head>
<body>
<h1>Hello, World!</h1>
<p>This is a response from mini_http server.</p>
</body>
</html>)";

            mini_http::http::response resp(mini_http::http::status::ok);
            resp.header().content_type("text/html");
            resp.header().server("mini_http/0.1.0");
            resp.header().content_length(body.size());
            resp.body().assign(body.begin(), body.end());
            sess->send_response_and_close(resp);
        });

        server.get("/health", [](std::shared_ptr<mini_http::net::session> sess, mini_http::http::request) {
            sess->send_text(mini_http::http::status::ok, "OK");
        });

        // Start server
        server.start();

        std::cout << "Listening on http://0.0.0.0:" << port << "/\n";
        std::cout << "Routes:\n";
        std::cout << "  GET /       - Hello World page\n";
        std::cout << "  GET /health - Health check\n";
        std::cout << "\nPress Ctrl+C to stop.\n\n";

        // Run the io_context
        ioc->run();

        std::cout << "\nServer stopped.\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

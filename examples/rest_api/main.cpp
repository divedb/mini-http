/**
 * @file main.cpp
 * @brief Simple REST API example (key-value store)
 */

#include <mini_http/mini_http.hpp>

#include <iostream>
#include <csignal>
#include <memory>
#include <unordered_map>
#include <mutex>

namespace {

std::weak_ptr<asio::io_context> g_ioc;

void signal_handler(int) {
    if (auto ioc = g_ioc.lock()) {
        ioc->stop();
    }
}

// Simple in-memory key-value store
std::unordered_map<std::string, std::string> g_store;
std::mutex g_store_mutex;

} // anonymous namespace

int main(int argc, char* argv[]) {
    try {
        unsigned short port = 8080;
        if (argc > 1) {
            port = static_cast<unsigned short>(std::stoi(argv[1]));
        }

        std::cout << "mini_http REST API Example\n";
        std::cout << "==========================\n\n";

        auto ioc = std::make_shared<asio::io_context>();
        g_ioc = ioc;

        std::signal(SIGINT, signal_handler);
        std::signal(SIGTERM, signal_handler);

        mini_http::server::server server(*ioc);
        server.bind(port);

        // GET / - API info
        server.get("/", [](std::shared_ptr<mini_http::net::session> sess, mini_http::http::request) {
            std::string body = R"({"name": "mini_http", "version": "0.1.0"})";
            sess->send_text(mini_http::http::status::ok, body);
        });

        // GET /store - List all keys
        server.get("/store", [](std::shared_ptr<mini_http::net::session> sess, mini_http::http::request) {
            std::string body = "{\"keys\": [";
            bool first = true;

            {
                std::lock_guard<std::mutex> lock(g_store_mutex);
                for (const auto& kv : g_store) {
                    if (!first) body += ", ";
                    body += "\"" + kv.first + "\"";
                    first = false;
                }
            }

            body += "]}";
            sess->send_text(mini_http::http::status::ok, body);
        });

        // GET /store/* - Get value for key
        server.get("/store/*", [](std::shared_ptr<mini_http::net::session> sess, mini_http::http::request req) {
            std::string_view target = req.header().target();
            std::string key;
            if (target.length() > 7) {
                key = std::string(target.substr(7));
            }

            std::string value;
            {
                std::lock_guard<std::mutex> lock(g_store_mutex);
                auto it = g_store.find(key);
                if (it != g_store.end()) {
                    value = it->second;
                }
            }

            if (value.empty()) {
                sess->send_404();
            } else {
                std::string body = "{\"key\": \"" + key + "\", \"value\": \"" + value + "\"}";
                sess->send_text(mini_http::http::status::ok, body);
            }
        });

        // POST /store/* - Set value for key
        server.post("/store/*", [](std::shared_ptr<mini_http::net::session> sess, mini_http::http::request req) {
            std::string_view target = req.header().target();
            std::string key;
            if (target.length() > 7) {
                key = std::string(target.substr(7));
            }

            std::string value(req.body().begin(), req.body().end());

            {
                std::lock_guard<std::mutex> lock(g_store_mutex);
                g_store[key] = value;
            }

            std::string body = "{\"key\": \"" + key + "\", \"value\": \"" + value + "\"}";
            sess->send_text(mini_http::http::status::created, body);
        });

        // DELETE /store/* - Delete key
        server.del("/store/*", [](std::shared_ptr<mini_http::net::session> sess, mini_http::http::request req) {
            std::string_view target = req.header().target();
            std::string key;
            if (target.length() > 7) {
                key = std::string(target.substr(7));
            }

            bool found = false;
            {
                std::lock_guard<std::mutex> lock(g_store_mutex);
                auto it = g_store.find(key);
                if (it != g_store.end()) {
                    g_store.erase(it);
                    found = true;
                }
            }

            if (found) {
                sess->send_text(mini_http::http::status::no_content, "");
            } else {
                sess->send_404();
            }
        });

        server.start();

        std::cout << "Server listening on port " << port << "\n\n";
        std::cout << "API Endpoints:\n";
        std::cout << "  GET  /             - API info\n";
        std::cout << "  GET  /store        - List all keys\n";
        std::cout << "  GET  /store/{key}  - Get value\n";
        std::cout << "  POST /store/{key}  - Set value (body = value)\n";
        std::cout << "  DELETE /store/{key} - Delete key\n";
        std::cout << "\nExample usage:\n";
        std::cout << "  curl http://localhost:" << port << "/\n";
        std::cout << "  curl http://localhost:" << port << "/store\n";
        std::cout << "  curl -X POST -d 'hello world' http://localhost:" << port << "/store/greeting\n";
        std::cout << "  curl http://localhost:" << port << "/store/greeting\n";
        std::cout << "  curl -X DELETE http://localhost:" << port << "/store/greeting\n";
        std::cout << "\nPress Ctrl+C to stop.\n\n";

        ioc->run();

        std::cout << "Server stopped.\n";
        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

# mini_http

A modern C++20 HTTP/1.0 library and server framework built on standalone Asio.

## Features

- **HTTP/1.0 Protocol**: Complete implementation of HTTP/1.0 specification
- **Modern C++20**: Uses concepts, ranges, std::span, and other modern features
- **Standalone Asio**: No Boost dependency required
- **Clean Architecture**: Layered design inspired by Boost.Beast
- **Incremental Parsing**: Buffer-driven parser with state machine
- **Extensible**: Router, middleware, and handler abstractions
- **Well Tested**: Comprehensive unit and integration tests

## Requirements

- **Compiler**: C++20 compliant compiler (GCC 10+, Clang 12+, MSVC 19.28+)
- **CMake**: 3.16 or later
- **Asio**: Standalone Asio (included as git submodule)

## Quick Start

### 1. Clone the Repository

```bash
# Clone with submodules
git clone --recursive https://github.com/username/mini-http.git

# Or clone first, then initialize submodules
git clone https://github.com/username/mini-http.git
cd mini-http
git submodule update --init --recursive
```

### 2. Build the Project

```bash
# Create build directory
mkdir build && cd build

# Configure
cmake ..

# Build
cmake --build .

# Or build with specific options
cmake -DCMAKE_BUILD_TYPE=Debug -DMINI_HTTP_ENABLE_SANITIZERS=ON ..
cmake --build .
```

### 3. Run the Hello World Example

```bash
./bin/hello_server
```

### 4. Run Tests

```bash
# Build and run tests
cmake --build . --target all
ctest --output-on-failure

# Or run tests directly
./bin/mini_http_unit_tests
```

## Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `MINI_HTTP_BUILD_EXAMPLES` | ON | Build example programs |
| `MINI_HTTP_BUILD_TESTS` | ON | Build tests |
| `MINI_HTTP_BUILD_SHARED` | OFF | Build shared library |
| `MINI_HTTP_ENABLE_SANITIZERS` | OFF | Enable sanitizers (AddressSanitizer, UBSan) |

## Project Structure

```
mini-http/
├── cmake/                    # CMake configuration scripts
│   ├── CompilerOptions.cmake # Compiler flags and warnings
│   ├── Dependencies.cmake    # External dependencies setup
│   └── mini_http-config.cmake.in
├── include/mini_http/        # Public headers
│   ├── core/                 # Core utilities (error, buffer, string)
│   ├── http/                 # HTTP protocol types
│   ├── net/                  # Network abstractions
│   ├── server/               # Server framework
│   └── mini_http.hpp         # Main include header
├── src/                      # Implementation files
│   ├── core/
│   ├── http/
│   ├── net/
│   └── server/
├── examples/                 # Example programs
│   ├── hello/                # Hello world server
│   ├── static_server/        # Static file server
│   ├── echo/                 # Echo server
│   └── form_post/            # Form POST handler
├── tests/                    # Test suite
│   ├── unit/                 # Unit tests
│   └── integration/          # Integration tests
├── third_party/              # External dependencies
│   └── asio/                 # Standalone Asio (git submodule)
├── CMakeLists.txt            # Top-level CMake configuration
└── README.md                 # This file
```

## Usage Example

```cpp
#include <mini_http/mini_http.hpp>
#include <iostream>

int main() {
    // Create server
    mini_http::server::server server(8080);

    // Add routes
    server.router().get("/", [](auto& ctx) {
        ctx.response().set_body("Hello, World!");
    });

    server.router().get("/api/echo", [](auto& ctx) {
        auto target = ctx.request().header().target();
        ctx.response().set_body(std::string(target));
    });

    // Start server
    server.start();

    return 0;
}
```

## Architecture

mini_http follows a layered architecture inspired by Boost.Beast:

```
┌─────────────────────────────────────────┐
│           Application Layer             │
│  (handler, router, middleware)          │
├─────────────────────────────────────────┤
│           Protocol Layer                │
│  (message, parser, serializer)          │
├─────────────────────────────────────────┤
│           Network Layer                 │
│  (connection, session, acceptor)        │
├─────────────────────────────────────────┤
│           Core Layer                    │
│  (error, buffer, utilities)             │
└─────────────────────────────────────────┘
```

## HTTP/1.0 Features

- [x] Request/Response parsing
- [x] Incremental parser with state machine
- [x] Header field handling (case-insensitive)
- [x] Content-Length body parsing
- [x] All standard methods (GET, HEAD, POST, PUT, DELETE, OPTIONS)
- [x] URL routing with path parameters (`:id`)
- [x] Middleware support
- [x] Error page generation
- [x] Keep-alive support (HTTP/1.1)

## Not Implemented (by design)

These features are out of scope for this project:

- HTTP/1.1 chunked encoding
- HTTP/2 and HTTP/3
- WebSocket
- TLS/SSL
- CGI/FastCGI

## Development

### Adding Asio as a Submodule

If you need to add Asio manually:

```bash
git submodule add https://github.com/chriskohlhoff/asio.git third_party/asio
git submodule update --init --recursive
```

### Running Tests with Coverage

```bash
cmake -DCMAKE_BUILD_TYPE=Debug -DMINI_HTTP_ENABLE_SANITIZERS=ON ..
cmake --build .
ctest --output-on-failure
```

## License

MIT License

## Acknowledgments

- [Boost.Beast](https://github.com/boostorg/beast) for architectural inspiration
- [Asio](https://think-async.com/Asio/) for the excellent async I/O library
- [Google Test](https://github.com/google/googletest) for testing framework

## Status

**Complete** - All 9 phases implemented.

### Implementation Progress

| Phase | Description | Status |
|-------|-------------|--------|
| 1 | Project Skeleton | ✅ Complete |
| 2 | Core Infrastructure | ✅ Complete |
| 3 | HTTP Basic Types | ✅ Complete |
| 4 | HTTP Parser | ✅ Complete |
| 5 | HTTP Serializer | ✅ Complete |
| 6 | Network Layer | ✅ Complete |
| 7 | Server Framework | ✅ Complete |
| 8 | Examples & Tests | ✅ Complete |
| 9 | Documentation | ✅ Complete |

### Test Coverage

- **127 unit tests** covering core, HTTP, and server modules
- **16 integration tests** for parser/serializer round-trips
- **Total: 143 tests, all passing**

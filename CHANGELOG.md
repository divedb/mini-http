# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.0] - 2025-01-10

### Added

#### Core Module
- `buffer.hpp` - Buffer types (`mutable_buffer`, `const_buffer`, `flat_buffer`, `multi_buffer`)
- `error.hpp` - Error code enumeration and handling
- `error_category.hpp` - Error category implementations
- `string.hpp` - String utilities (`iequals`, `trim`, `split`, `is_token`)
- `result.hpp` - `Result<T>` type with `ok()` and `fail()` helpers

#### HTTP Module
- `method.hpp` - HTTP methods enum with parsing and string conversion
- `version.hpp` - HTTP versions (HTTP/1.0, HTTP/1.1)
- `status.hpp` - Complete HTTP status codes with reason phrases
- `field.hpp` - Standard header field names enum
- `fields.hpp` - Case-insensitive header field container
- `header.hpp` - `request_header` and `response_header` classes
- `message.hpp` - `request` and `response` message types
- `parser.hpp` - Incremental HTTP request/response parser
- `serializer.hpp` - HTTP request/response serializer

#### Network Module
- `acceptor.hpp` - TCP connection acceptor wrapper
- `connection.hpp` - TCP socket wrapper with buffer management
- `session.hpp` - HTTP session with parser/serializer integration

#### Server Module
- `handler.hpp` - Request handler and middleware types
- `router.hpp` - URL routing with path parameters
- `server.hpp` - HTTP server class

#### Examples
- `hello_server` - Basic "Hello World" HTTP server
- `rest_api_server` - REST API example with key-value store

#### Tests
- 127 unit tests covering all modules
- 16 integration tests for round-trip validation

### Changed
- Initial release

### Fixed
- N/A (initial release)

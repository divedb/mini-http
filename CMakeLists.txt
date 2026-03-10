# =============================================================================
# mini_http - A Modern C++20 HTTP/1.0 Library
# =============================================================================
#
# Build requirements:
#   - CMake 3.16+
#   - C++20 compiler
#   - Standalone Asio (git submodule)
#
# Build instructions:
#   mkdir build && cd build
#   cmake ..
#   cmake --build .
#
# =============================================================================

cmake_minimum_required(VERSION 3.16)

project(mini_http
    VERSION 0.1.0
    DESCRIPTION "A modern C++20 HTTP/1.0 library using standalone Asio"
    LANGUAGES CXX
    HOMEPAGE_URL "https://github.com/username/mini-http"
)

# =============================================================================
# Options
# =============================================================================

option(MINI_HTTP_BUILD_EXAMPLES "Build example programs" ON)
option(MINI_HTTP_BUILD_TESTS "Build tests" ON)
option(MINI_HTTP_BUILD_SHARED "Build shared library" OFF)
option(MINI_HTTP_ENABLE_SANITIZERS "Enable sanitizers for debug builds" OFF)

# =============================================================================
# Configuration
# =============================================================================

# Include cmake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(CompilerOptions)
include(Dependencies)

# =============================================================================
# Library Target
# =============================================================================

# Source files
set(MINI_HTTP_SOURCES
    src/core/error.cpp
    src/core/string.cpp
    src/http/auth.cpp
    src/http/cache.cpp
    src/http/content_negotiation.cpp
    src/http/date.cpp
    src/http/field.cpp
    src/http/media_type.cpp
    src/http/method.cpp
    src/http/parser.cpp
    src/http/serializer.cpp
    src/http/status.cpp
    src/http/url.cpp
    src/http/version.cpp
    src/net/acceptor.cpp
    src/server/handler.cpp
    src/server/router.cpp
    src/server/server.cpp
)

# Header files
set(MINI_HTTP_HEADERS
    include/mini_http/mini_http.hpp
    include/mini_http/core/buffer.hpp
    include/mini_http/core/error.hpp
    include/mini_http/core/error_category.hpp
    include/mini_http/core/result.hpp
    include/mini_http/core/string.hpp
    include/mini_http/http/auth.hpp
    include/mini_http/http/cache.hpp
    include/mini_http/http/content_negotiation.hpp
    include/mini_http/http/date.hpp
    include/mini_http/http/field.hpp
    include/mini_http/http/fields.hpp
    include/mini_http/http/header.hpp
    include/mini_http/http/message.hpp
    include/mini_http/http/method.hpp
    include/mini_http/http/parser.hpp
    include/mini_http/http/serializer.hpp
    include/mini_http/http/status.hpp
    include/mini_http/http/url.hpp
    include/mini_http/http/version.hpp
    include/mini_http/net/acceptor.hpp
    include/mini_http/net/connection.hpp
    include/mini_http/net/session.hpp
    include/mini_http/server/handler.hpp
    include/mini_http/server/router.hpp
    include/mini_http/server/server.hpp
)

# Create library
if(MINI_HTTP_BUILD_SHARED)
    add_library(mini_http SHARED ${MINI_HTTP_SOURCES} ${MINI_HTTP_HEADERS})
else()
    add_library(mini_http STATIC ${MINI_HTTP_SOURCES} ${MINI_HTTP_HEADERS})
endif()

add_library(mini_http::mini_http ALIAS mini_http)

# Set library properties
set_target_properties(mini_http PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    OUTPUT_NAME mini_http
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# Include directories
target_include_directories(mini_http
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Link dependencies (Asio is header-only)
target_link_asio(mini_http)

# Compiler features
target_compile_features(mini_http PUBLIC cxx_std_20)

# Enable sanitizers if requested
if(MINI_HTTP_ENABLE_SANITIZERS)
    enable_sanitizers(mini_http)
endif()

# =============================================================================
# Examples
# =============================================================================

if(MINI_HTTP_BUILD_EXAMPLES)
    add_subdirectory(examples/hello)
    add_subdirectory(examples/rest_api)
endif()

# =============================================================================
# Tests
# =============================================================================

if(MINI_HTTP_BUILD_TESTS)
    enable_testing()
    setup_googletest()
    add_subdirectory(tests)
endif()

# =============================================================================
# Installation
# =============================================================================

include(GNUInstallDirs)

# Install library
install(TARGETS mini_http
    EXPORT mini_http-targets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Install headers
install(DIRECTORY include/mini_http
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.hpp"
)

# Install cmake config files
install(EXPORT mini_http-targets
    FILE mini_http-targets.cmake
    NAMESPACE mini_http::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mini_http
)

# Generate and install package config
include(CMakePackageConfigHelpers)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/mini_http-config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/mini_http-config.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mini_http
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/mini_http-config-version.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/mini_http-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/mini_http-config-version.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mini_http
)

# =============================================================================
# Summary
# =============================================================================

message(STATUS "")
message(STATUS "mini_http ${PROJECT_VERSION} Configuration Summary")
message(STATUS "==========================================")
message(STATUS "  Build type:        ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard:      ${CMAKE_CXX_STANDARD}")
message(STATUS "  Compiler:          ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "  Build examples:    ${MINI_HTTP_BUILD_EXAMPLES}")
message(STATUS "  Build tests:       ${MINI_HTTP_BUILD_TESTS}")
message(STATUS "  Shared library:    ${MINI_HTTP_BUILD_SHARED}")
message(STATUS "  Sanitizers:        ${MINI_HTTP_ENABLE_SANITIZERS}")
message(STATUS "")

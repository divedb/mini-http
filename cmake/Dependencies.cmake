# mini_http - Dependencies
#
# This module configures external dependencies for the project.

# =============================================================================
# Standalone Asio Configuration
# =============================================================================

# Asio is header-only, we only need to find the include directory
find_path(ASIO_INCLUDE_DIR
    NAMES asio.hpp
    PATHS
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/asio/asio/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/asio/include"
    NO_DEFAULT_PATH
)

if(NOT ASIO_INCLUDE_DIR)
    message(FATAL_ERROR
        "Asio not found! Please initialize git submodules:\n"
        "  git submodule update --init --recursive"
    )
endif()

message(STATUS "Found Asio at: ${ASIO_INCLUDE_DIR}")

# Function to configure Asio for a target
function(target_link_asio target)
    # Use BUILD_INTERFACE generator expression for Asio include dir
    # This prevents CMake from complaining about source directory paths in export
    # We use regular include (not SYSTEM) to ensure our Asio is found before system Asio
    target_include_directories(${target} PUBLIC
        $<BUILD_INTERFACE:${ASIO_INCLUDE_DIR}>
    )
    target_compile_definitions(${target} PUBLIC
        ASIO_STANDALONE          # Use standalone Asio (not Boost.Asio)
        ASIO_NO_DEPRECATED       # Disable deprecated APIs
        ASIO_DISABLE_VISIBILITY  # Disable visibility attributes
    )

    # Suppress warnings from Asio headers (which we cannot control)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(${target} PUBLIC
            -Wno-old-style-cast
            -Wno-sign-conversion
            -Wno-shadow
            -Wno-shorten-64-to-32
            -Wno-implicit-int-conversion
        )
    endif()

    # Asio requires threading on most platforms
    find_package(Threads REQUIRED)
    target_link_libraries(${target} PUBLIC Threads::Threads)
endfunction()

# =============================================================================
# Google Test Configuration (for tests)
# =============================================================================

function(setup_googletest)
    option(MINI_HTTP_USE_SYSTEM_GTEST "Use system-installed Google Test" OFF)

    if(MINI_HTTP_USE_SYSTEM_GTEST)
        find_package(GTest REQUIRED)
    else()
        # Download Google Test if not present
        include(FetchContent)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.14.0
            GIT_SHALLOW TRUE
        )

        # For Windows: Prevent overriding the parent project's compiler/linker settings
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

        # Disable Google Test's own tests
        set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

        FetchContent_MakeAvailable(googletest)
    endif()
endfunction()


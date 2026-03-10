# mini_http - Tests
#
# This directory contains unit tests and integration tests.

# =============================================================================
# Unit Tests
# =============================================================================

# Collect unit test sources
file(GLOB_RECURSE UNIT_TEST_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/unit/*.cpp"
)

if(UNIT_TEST_SOURCES)
    add_executable(mini_http_unit_tests ${UNIT_TEST_SOURCES})

    target_link_libraries(mini_http_unit_tests PRIVATE
        mini_http::mini_http
        GTest::gtest
        GTest::gtest_main
    )

    # Enable sanitizers for tests if requested
    if(MINI_HTTP_ENABLE_SANITIZERS)
        enable_sanitizers(mini_http_unit_tests)
    endif()

    # Register tests with CTest
    include(GoogleTest)
    gtest_discover_tests(mini_http_unit_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        PROPERTIES
            LABELS "unit"
    )
else()
    message(STATUS "No unit test sources found")
endif()

# =============================================================================
# Integration Tests
# =============================================================================

# Collect integration test sources
file(GLOB_RECURSE INTEGRATION_TEST_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/integration/*.cpp"
)

if(INTEGRATION_TEST_SOURCES)
    add_executable(mini_http_integration_tests ${INTEGRATION_TEST_SOURCES})

    target_link_libraries(mini_http_integration_tests PRIVATE
        mini_http::mini_http
        GTest::gtest
        GTest::gtest_main
    )

    # Enable sanitizers for tests if requested
    if(MINI_HTTP_ENABLE_SANITIZERS)
        enable_sanitizers(mini_http_integration_tests)
    endif()

    # Register tests with CTest
    include(GoogleTest)
    gtest_discover_tests(mini_http_integration_tests
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        PROPERTIES
            LABELS "integration"
    )
else()
    message(STATUS "No integration test sources found")
endif()

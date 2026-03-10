# mini_http - Hello World Example
#
# This example demonstrates the minimal usage of mini_http library.

add_executable(hello_server main.cpp)

target_link_libraries(hello_server PRIVATE mini_http::mini_http)

set_target_properties(hello_server PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

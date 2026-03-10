# mini_http - REST API Example

add_executable(rest_api_server
    main.cpp
)

target_link_libraries(rest_api_server PRIVATE
    mini_http::mini_http
)

set_target_properties(rest_api_server PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# mini_http - Compiler Options
#
# This module sets up compiler options and warnings for the project.

# Require C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Position Independent Code for shared libraries
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Export compile commands for IDE integration
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Helper function to set default build type
function(set_default_build_type default_type)
    if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
        set(CMAKE_BUILD_TYPE "${default_type}" CACHE STRING "Build type" FORCE)
        set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS
            "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
    endif()
endfunction()

# Default to Release build
set_default_build_type(Release)

# Common compiler flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    # GCC warning flags
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
        -Wnon-virtual-dtor
        -Wold-style-cast
        -Wcast-align
        -Wunused
        -Woverloaded-virtual
        -Wmisleading-indentation
        -Wduplicated-cond
        -Wlogical-op
        -Wnull-dereference
        -Wformat=2
    )

    # Debug flags
    set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -fsanitize=address,undefined")

    # Release flags
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

    # RelWithDebInfo flags
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g -DNDEBUG")

elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|AppleClang")
    # Clang/AppleClang warning flags
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
        -Wnon-virtual-dtor
        -Wold-style-cast
        -Wcast-align
        -Wunused
        -Woverloaded-virtual
        -Wnull-dereference
        -Wformat=2
    )

    # Debug flags
    set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -fsanitize=address,undefined")

    # Release flags
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

    # RelWithDebInfo flags
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g -DNDEBUG")

elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    # Warning level 4
    add_compile_options(/W4)

    # Disable specific MSVC warnings
    add_compile_options(
        /wd4251  # class needs to have dll-interface
        /wd4275  # non dll-interface class used as base for dll-interface class
    )

    # Debug flags
    set(CMAKE_CXX_FLAGS_DEBUG "/Od /Zi /MDd")

    # Release flags
    set(CMAKE_CXX_FLAGS_RELEASE "/O2 /DNDEBUG /MD")

    # RelWithDebInfo flags
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "/O2 /Zi /DNDEBUG /MD")
endif()

# Helper function to enable sanitizers (for development/testing)
function(enable_sanitizers target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
        target_compile_options(${target} PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
        target_link_options(${target} PRIVATE
            -fsanitize=address,undefined
        )
    endif()
endfunction()

# Helper function to add warning flags to a specific target
# This allows third-party dependencies to be excluded from warnings
function(target_enable_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
            -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Wunused
            -Woverloaded-virtual -Wmisleading-indentation -Wduplicated-cond
            -Wlogical-op -Wnull-dereference -Wformat=2
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang|AppleClang")
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow
            -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Wunused
            -Woverloaded-virtual -Wnull-dereference -Wformat=2
        )
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
        target_compile_options(${target} PRIVATE /W4)
    endif()
endfunction()

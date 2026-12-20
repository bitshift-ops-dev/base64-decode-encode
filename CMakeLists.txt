cmake_minimum_required(VERSION 3.16)
project(base64 C)

# Set Standards
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

option(BUILD_TESTS "Build the Base64 unit tests" ON)
option(BUILD_BENCH "Build the Base64 benchmark executable" ON)
option(CLI "Build the Base64 CLI executable" OFF)

# Build Base64 as a reusable static library
add_library(base64_lib STATIC src/base64.c)
set_target_properties(base64_lib PROPERTIES OUTPUT_NAME base64)
target_include_directories(base64_lib PUBLIC include)

# Compile Flags
if(MSVC)
    target_compile_options(base64_lib PRIVATE /W4 /WX)
else()
    target_compile_options(base64_lib PRIVATE -Wall -Wextra -Werror)
endif()

# Optional CLI build
if(CLI)
    add_executable(base64 src/cli.c)
    target_link_libraries(base64 PRIVATE base64_lib)

    if(MSVC)
        target_compile_options(base64 PRIVATE /W4 /WX)
    else()
        target_compile_options(base64 PRIVATE -Wall -Wextra -Werror)
    endif()
endif()

# Unit Testing
if(BUILD_TESTS)
    enable_testing()
    add_executable(test_base64 tests/rfc.test.c)
    target_link_libraries(test_base64 PRIVATE base64_lib)

    if(NOT MSVC)
        target_compile_options(test_base64 PRIVATE -g -fsanitize=address,undefined)
        target_link_options(test_base64 PRIVATE -fsanitize=address,undefined)
    endif()

    add_test(NAME base64_unit_tests COMMAND test_base64)
endif()

# Benchmark Executable
if(BUILD_BENCH)
    add_executable(bench_base64 tests/bench.test.c)
    target_link_libraries(bench_base64 PRIVATE base64_lib)
endif()

# Fallback demo executable
if(NOT BUILD_TESTS AND NOT CLI AND NOT BUILD_BENCH)
    add_executable(b64 src/main.c)
    target_link_libraries(b64 PRIVATE base64_lib)
endif()

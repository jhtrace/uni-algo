cmake_minimum_required(VERSION 3.12...3.28)

# Fuzz targets, they need Clang with libFuzzer:
# CXX=clang++ cmake -S test/fuzz -B build-fuzz && cmake --build build-fuzz
# ./build-fuzz/fuzz_utf8 -max_total_time=60

project(uni-algo-fuzz LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

set(FUZZ_FLAGS "-fsanitize=fuzzer,address,undefined;-fno-sanitize-recover=all;-fno-omit-frame-pointer")

foreach(target fuzz_utf8 fuzz_utf16)
    add_executable(${target} ${target}.cpp)
    # Header-only so the data tables are instrumented too
    target_compile_definitions(${target} PRIVATE UNI_ALGO_STATIC_DATA)
    target_compile_options(${target} PRIVATE ${FUZZ_FLAGS})
    target_link_options(${target} PRIVATE ${FUZZ_FLAGS})
endforeach()

# Benchmark: uni-algo compared with other Unicode libraries.
# See bench/README.md for how to run it and how to read the results.

cmake_minimum_required(VERSION 3.16)

project(uni-algo-bench LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Lets the linker drop unused functions and tables. Applied to every library,
# it mostly matters for the binary size comparison.
option(BENCH_GC_SECTIONS "Build everything with -ffunction-sections -fdata-sections and link with --gc-sections" ON)
if(BENCH_GC_SECTIONS AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT APPLE)
    add_compile_options(-ffunction-sections -fdata-sections)
    add_link_options(-Wl,--gc-sections)
endif()

option(BENCH_ICU "Benchmark ICU (system package)" ON)
option(BENCH_SIMDUTF "Benchmark simdutf" ON)
option(BENCH_UTF8PROC "Benchmark utf8proc" ON)
option(BENCH_CPP_UNICODELIB "Benchmark cpp-unicodelib" ON)
# libunicode generates its tables from the UCD at build time; it downloads the
# UCD from unicode.org unless LIBUNICODE_UCD_DIR points to an extracted copy.
option(BENCH_LIBUNICODE "Benchmark libunicode (needs C++20)" ON)

# Library versions used for the published results (see results/README.md)
set(BENCH_SIMDUTF_TAG v9.5.1)
set(BENCH_UTF8PROC_TAG v2.12.0)
set(BENCH_CPP_UNICODELIB_TAG v18.0.0)
set(BENCH_LIBUNICODE_TAG v0.9.5)

include(FetchContent)

# uni-algo from this repository (the parent directory)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/.. uni-algo)

function(bench_target name)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
endfunction()

bench_target(make_inputs make_inputs.cpp)
target_link_libraries(make_inputs PRIVATE uni-algo::uni-algo)

bench_target(bench_uni_algo bench_uni_algo.cpp)
target_link_libraries(bench_uni_algo PRIVATE uni-algo::uni-algo)
bench_target(size_uni_algo size_uni_algo.cpp)
target_link_libraries(size_uni_algo PRIVATE uni-algo::uni-algo)

# An older uni-algo release, built from a tag of this repository with the same
# settings, to measure the change between releases (bench_uni_algo_baseline).
set(BENCH_UNI_ALGO_BASELINE "" CACHE STRING "uni-algo git tag to compare with, e.g. v1.3.0 (empty: off)")
if(BENCH_UNI_ALGO_BASELINE)
    FetchContent_Declare(uni_algo_baseline
        GIT_REPOSITORY ${CMAKE_CURRENT_SOURCE_DIR}/..
        GIT_TAG ${BENCH_UNI_ALGO_BASELINE})
    FetchContent_GetProperties(uni_algo_baseline)
    if(NOT uni_algo_baseline_POPULATED)
        FetchContent_Populate(uni_algo_baseline)
    endif()
    add_library(uni_algo_baseline STATIC ${uni_algo_baseline_SOURCE_DIR}/src/data.cpp)
    target_include_directories(uni_algo_baseline PUBLIC ${uni_algo_baseline_SOURCE_DIR}/include)
    bench_target(bench_uni_algo_baseline bench_uni_algo.cpp)
    target_link_libraries(bench_uni_algo_baseline PRIVATE uni_algo_baseline)
    target_compile_definitions(bench_uni_algo_baseline PRIVATE
        "BENCH_LIBRARY_NAME=\"uni-algo ${BENCH_UNI_ALGO_BASELINE}\"")
endif()

if(BENCH_ICU)
    find_package(ICU REQUIRED COMPONENTS uc i18n)
    bench_target(bench_icu bench_icu.cpp)
    target_link_libraries(bench_icu PRIVATE ICU::uc ICU::i18n)
    bench_target(size_icu size_icu.cpp)
    target_link_libraries(size_icu PRIVATE ICU::uc ICU::i18n)
endif()

if(BENCH_SIMDUTF)
    set(SIMDUTF_TESTS OFF CACHE BOOL "" FORCE)
    set(SIMDUTF_BENCHMARKS OFF CACHE BOOL "" FORCE)
    set(SIMDUTF_TOOLS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(simdutf
        GIT_REPOSITORY https://github.com/simdutf/simdutf.git
        GIT_TAG ${BENCH_SIMDUTF_TAG}
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(simdutf)
    bench_target(bench_simdutf bench_simdutf.cpp)
    target_link_libraries(bench_simdutf PRIVATE simdutf::simdutf)
endif()

if(BENCH_UTF8PROC)
    set(UTF8PROC_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(UTF8PROC_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(utf8proc
        GIT_REPOSITORY https://github.com/JuliaStrings/utf8proc.git
        GIT_TAG ${BENCH_UTF8PROC_TAG}
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(utf8proc)
    bench_target(bench_utf8proc bench_utf8proc.cpp)
    target_link_libraries(bench_utf8proc PRIVATE utf8proc)
    bench_target(size_utf8proc size_utf8proc.cpp)
    target_link_libraries(size_utf8proc PRIVATE utf8proc)
endif()

if(BENCH_CPP_UNICODELIB)
    # Header-only; only the sources are needed
    FetchContent_Declare(cpp_unicodelib
        GIT_REPOSITORY https://github.com/yhirose/cpp-unicodelib.git
        GIT_TAG ${BENCH_CPP_UNICODELIB_TAG}
        GIT_SHALLOW TRUE)
    FetchContent_GetProperties(cpp_unicodelib)
    if(NOT cpp_unicodelib_POPULATED)
        FetchContent_Populate(cpp_unicodelib)
    endif()
    bench_target(bench_cpp_unicodelib bench_cpp_unicodelib.cpp)
    target_include_directories(bench_cpp_unicodelib PRIVATE ${cpp_unicodelib_SOURCE_DIR})
    bench_target(size_cpp_unicodelib size_cpp_unicodelib.cpp)
    target_include_directories(size_cpp_unicodelib PRIVATE ${cpp_unicodelib_SOURCE_DIR})
endif()

if(BENCH_LIBUNICODE)
    set(LIBUNICODE_TESTING OFF CACHE BOOL "" FORCE)
    set(LIBUNICODE_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(LIBUNICODE_TOOLS OFF CACHE BOOL "" FORCE)
    set(LIBUNICODE_BENCHMARK OFF CACHE BOOL "" FORCE)
    set(LIBUNICODE_BUILD_STATIC ON CACHE BOOL "" FORCE)
    set(CMAKE_CXX_STANDARD 20)
    FetchContent_Declare(libunicode
        GIT_REPOSITORY https://github.com/contour-terminal/libunicode.git
        GIT_TAG ${BENCH_LIBUNICODE_TAG}
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(libunicode)
    bench_target(bench_libunicode bench_libunicode.cpp)
    target_link_libraries(bench_libunicode PRIVATE unicode::unicode)
    bench_target(size_libunicode size_libunicode.cpp)
    target_link_libraries(size_libunicode PRIVATE unicode::unicode)
endif()

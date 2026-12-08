# Installation

The quickest way is CMake FetchContent, shown first in the [README](../README.md#quick-start). All the options:

<details><summary><b>Single include</b></summary><p>

Every release has two single header files attached: `uni_algo.h` (everything in `uni_algo/all.h`)
and `uni_algo_ext.h` (the same plus the extensions in `uni_algo/ext`). Use one of them.
The latest ones: https://github.com/jhtrace/uni-algo/releases/latest/download/uni_algo.h
and https://github.com/jhtrace/uni-algo/releases/latest/download/uni_algo_ext.h

Put the file in your project and `#include "uni_algo.h"`. It is the header-only version
of the library (it defines `UNI_ALGO_STATIC_DATA`), so there is nothing to compile or link,
`una::locale::system()` is not available, and the library can be used in `constexpr` code with C++20.
The defines from `uni_algo/config.h` work with it too: define them before the `#include`,
for example `UNI_ALGO_DISABLE_NORM` to leave out the Normalization module and its data.
The license notices are at the end of the file.

The files are made from the sources by [tools/single_include.py](../tools/single_include.py):

```
python3 tools/single_include.py --output-dir single_include
```

CI runs the whole test suite with the single header on every change
(see [.github/workflows/single-include.yml](../.github/workflows/single-include.yml)),
and the same workflow attaches the files to a release when it is published.

Note: the single header of the original project (https://github.com/uni-algo/uni-algo-single-include)
still contains version 1.2.0 (Unicode 15.1.0).

</p></details>

<details><summary><b>vcpkg</b></summary><p>

Note: the vcpkg port currently installs the original version 1.2.0 (Unicode 15.1.0).
To get the latest version, use CMake FetchContent with `GIT_REPOSITORY https://github.com/jhtrace/uni-algo.git`
or add the source to your project directly.

In vcpkg classic mode you can install the library with `vcpkg install uni-algo` and then handle it the way you prefer.

In vcpkg manifest mode you can add the library to your project's vcpkg.json file as a dependency:

```json
{
  "name": "your-app-name",
  "version": "0.1.0",
  "dependencies": [
    {
      "name": "uni-algo"
    }
  ]
}
```

Then add to your project's CMakeLists.txt:

```cmake
find_package(uni-algo CONFIG REQUIRED)

target_link_libraries(${PROJECT_NAME} PRIVATE uni-algo::uni-algo)
```

And then build your project with the vcpkg toolchain:

```
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=path_to_vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build
```

For reference: https://learn.microsoft.com/en-us/vcpkg/examples/manifest-mode-cmake

</p></details>

<details><summary><b>CMake add_subdirectory</b></summary><p>

Add to your CMakeLists.txt:

```cmake
# CMake option example (enable header-only version)
# set(UNI_ALGO_HEADER_ONLY ON CACHE INTERNAL "")
# Note that header-only makes the library constexpr

add_subdirectory(repo) # The directory where you extracted this repository

# Config define example (disable normalization)
# target_compile_definitions(uni-algo PUBLIC UNI_ALGO_DISABLE_NORM)
# Note that you can ignore config defines if header-only is enabled
# because Unicode data that is not used won't be compiled anyway.

target_link_libraries(${PROJECT_NAME} PRIVATE uni-algo::uni-algo)
```
</p></details>

<details><summary><b>CMake find_package</b></summary><p>

Build and install the library first.

Steps for building and installing in release mode with a single-configuration generator, like the Unix Makefiles one:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build
```

Steps for building and installing in release mode with a multi-configuration generator, like the Visual Studio ones:

```
cmake -S . -B build
cmake --build build --config Release
cmake --install build --config Release
```

Then add to your CMakeLists.txt:

```cmake
find_package(uni-algo CONFIG REQUIRED)

target_link_libraries(${PROJECT_NAME} PRIVATE uni-algo::uni-algo)
```
</p></details>

<details><summary><b>CMake FetchContent</b></summary><p>

Add to your CMakeLists.txt:

```cmake
include(FetchContent)

FetchContent_Declare(uni-algo
  URL https://github.com/jhtrace/uni-algo/archive/v1.7.0.tar.gz
  FIND_PACKAGE_ARGS 1.4 CONFIG) # Download only if find_package(uni-algo 1.4 CONFIG)
                                # is unsuccessful (requires CMake 3.24 or higher)

# Or if you have Git installed (but it's always better to use the URL approach above)
# FetchContent_Declare(uni-algo
#   GIT_REPOSITORY https://github.com/jhtrace/uni-algo.git
#   GIT_SHALLOW ON  # Download the branch without its history
#   GIT_TAG v1.7.0) # The version you want to download

# Be aware that FetchContent_MakeAvailable requires CMake 3.14 or higher
FetchContent_MakeAvailable(uni-algo)

target_link_libraries(${PROJECT_NAME} PRIVATE uni-algo::uni-algo)
```
</p></details>

<details><summary><b>Manual use</b></summary><p>

Include the header file you want to use from the `include/uni_algo` directory and compile one file `src/data.cpp`.

For the header-only (and constexpr in C++20 or higher) version, add the `UNI_ALGO_STATIC_DATA` define
to your project and ignore the `src/data.cpp` file.

</p></details>

<details><summary><b>Testing</b></summary><p>

Note that test is a CMake project, not a subproject, so you need to do it like this:

Steps for testing in release mode with a single-configuration generator, like the Unix Makefiles one:

```
cmake -S test -B build_test -DCMAKE_BUILD_TYPE=Release -DDOWNLOAD_UNICODE_TEST_FILES=ON
cmake --build build_test
cd build_test
ctest --verbose
```

Steps for testing in release mode with a multi-configuration generator, like the Visual Studio ones:

```
cmake -S test -B build_test -DDOWNLOAD_UNICODE_TEST_FILES=ON
cmake --build build_test --config Release
cd build_test
ctest --verbose --build-config Release
```

For constexpr tests use `-DTEST_CONSTEXPR=ON` without `-DDOWNLOAD_UNICODE_TEST_FILES=ON`,<br>
and the Clang compiler is preferred for better testing because GCC/MSVC are less strict.<br>
For other options see `test/CMakeLists.txt`.
</p></details>

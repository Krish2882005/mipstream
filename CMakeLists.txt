cmake_minimum_required(VERSION 3.28)

project(mipstream
    VERSION 0.1.0
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(MIPSTREAM_BUILD_TESTS "Build GoogleTest suite" ON)

find_package(lz4 CONFIG REQUIRED)
if(MIPSTREAM_BUILD_TESTS)
    find_package(GTest CONFIG REQUIRED)
    include(CTest)
    include(GoogleTest)
endif()

add_library(mipstream_warnings INTERFACE)
if(MSVC)
    target_compile_options(mipstream_warnings INTERFACE /W4 /permissive- /Zc:__cplusplus /utf-8)
else()
    target_compile_options(mipstream_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

add_library(mipstream_core STATIC
    src/core/Crc32.cpp
    src/core/Downsample.cpp
    src/core/FileIo.cpp
)
target_include_directories(mipstream_core PUBLIC src)
target_link_libraries(mipstream_core PRIVATE mipstream_warnings)

if(MIPSTREAM_BUILD_TESTS)
    add_executable(mipstream_tests
        tests/Crc32Test.cpp
        tests/DownsampleTest.cpp
        tests/FileIoTest.cpp
        tests/MspFormatTest.cpp
    )
    target_link_libraries(mipstream_tests PRIVATE
        mipstream_core
        mipstream_warnings
        GTest::gtest_main
    )
    gtest_discover_tests(mipstream_tests DISCOVERY_MODE PRE_TEST)
endif()

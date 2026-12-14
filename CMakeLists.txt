cmake_minimum_required(VERSION 3.28)

project(mipstream
    VERSION 0.1.0
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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

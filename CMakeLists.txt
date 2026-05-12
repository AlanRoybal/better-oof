cmake_minimum_required(VERSION 3.20)
project(better-oof CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(oof-demos
    demos/main.cpp
    demos/implementations.cpp
    demos/bars_demo.cpp
    demos/text_demo.cpp
    demos/radar_demo.cpp
    demos/snow_demo.cpp
    demos/cursor_trail_demo.cpp
    demos/fireworks_demo.cpp
)

target_include_directories(oof-demos PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

# Silence common C++20 migration warnings on Apple Clang
if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(oof-demos PRIVATE -Wall -Wextra -Wno-deprecated-declarations)
endif()

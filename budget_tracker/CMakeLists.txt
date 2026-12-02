cmake_minimum_required(VERSION 3.16)
project(budget_tracker VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(budget_buddy
    src/main.cpp
    src/models.cpp
    src/input.cpp
    src/analytics.cpp
    src/ui.cpp
)

target_include_directories(budget_buddy PRIVATE include)

if(MSVC)
    target_compile_options(budget_buddy PRIVATE /W4)
else()
    target_compile_options(budget_buddy PRIVATE -Wall -Wextra -Wpedantic)
endif()
cmake_minimum_required(VERSION 3.16)
project(budget_tracker VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(budget_core
    src/models.cpp
    src/input.cpp
    src/analytics.cpp
    src/ui.cpp
)
target_include_directories(budget_core PUBLIC include)
add_executable(budget_buddy src/main.cpp)
target_link_libraries(budget_buddy PRIVATE budget_core)

function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()
enable_project_warnings(budget_core)
enable_project_warnings(budget_buddy)

option(BUDGET_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
if(BUDGET_ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
        target_compile_options(budget_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(budget_core PUBLIC -fsanitize=address,undefined)
    else()
        message(FATAL_ERROR "Sanitizers require GCC or Clang without MSVC mode")
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(budget_tests tests/budget_tests.cpp)
    target_link_libraries(budget_tests PRIVATE budget_core)
    enable_project_warnings(budget_tests)
    foreach(test_name money parsing storage analytics overflow console ui_overflow eof)
        add_test(NAME ${test_name} COMMAND budget_tests ${test_name})
        set_tests_properties(${test_name} PROPERTIES TIMEOUT 15)
    endforeach()
endif()

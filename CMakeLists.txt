cmake_minimum_required(VERSION 3.24)
project(IsleZero VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ISLEZERO_BUILD_CLIENT "Build the SDL2 debug client" OFF)

add_library(islezero_core STATIC
    src/sim/weapons.cpp
    src/sim/loot.cpp
    src/sim/zone.cpp
    src/sim/match.cpp
    src/sim/ai.cpp
    src/net/protocol.cpp
)
target_include_directories(islezero_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(islezero_core PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(islezero_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(islezero_sim src/app/headless_main.cpp)
target_link_libraries(islezero_sim PRIVATE islezero_core)

enable_testing()
add_executable(islezero_tests tests/test_main.cpp)
target_link_libraries(islezero_tests PRIVATE islezero_core)
add_test(NAME islezero_tests COMMAND islezero_tests)

if(MSVC)
    target_compile_options(islezero_sim PRIVATE /W4 /permissive- /utf-8)
    target_compile_options(islezero_tests PRIVATE /W4 /permissive- /utf-8)
endif()

if(ISLEZERO_BUILD_CLIENT)
    find_package(SDL2 CONFIG REQUIRED)
    add_executable(islezero_client src/app/client_main.cpp)
    target_link_libraries(islezero_client PRIVATE islezero_core SDL2::SDL2 SDL2::SDL2main)
    if(MSVC)
        target_compile_options(islezero_client PRIVATE /W4 /permissive- /utf-8)
    endif()
endif()

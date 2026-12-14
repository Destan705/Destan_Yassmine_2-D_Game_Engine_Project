cmake_minimum_required(VERSION 3.20)
project(sdk_example_game LANGUAGES CXX)

# Find the precompiled engine using EngineSDK_DIR
find_package(EngineSDK CONFIG REQUIRED)

# Independent gameplay module used by the engine-side module_check target
add_library(example_game MODULE example_game.cpp)
target_link_libraries(example_game PRIVATE EngineSDK::engine_core)

# Linux allows unresolved symbols in modules by default; catch missing engine symbols now
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(example_game PRIVATE "LINKER:--no-undefined")
endif()

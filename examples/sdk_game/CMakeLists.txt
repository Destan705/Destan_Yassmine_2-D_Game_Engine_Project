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

# Make the independent build directory directly openable as a game project
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/assets/scenes"
                    "${CMAKE_CURRENT_BINARY_DIR}/assets/textures"
                    "${CMAKE_CURRENT_BINARY_DIR}/assets/audio")
# Keep scene edits made in the editor when the example is rebuilt
if(NOT EXISTS "${CMAKE_CURRENT_BINARY_DIR}/assets/scenes/main.json")
    configure_file("assets/scenes/main.json" "assets/scenes/main.json" COPYONLY)
endif()

# Use the module filename generated for this operating system
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/project.json" CONTENT
    "{\n    \"version\": 1,\n    \"startupScene\": \"scenes/main.json\",\n    \"gameplayLibrary\": \"$<TARGET_FILE_NAME:example_game>\"\n}\n")

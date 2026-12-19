cmake_minimum_required(VERSION 3.20)
project(game_project LANGUAGES CXX)

find_package(EngineSDK CONFIG REQUIRED)

# Pick up new gameplay source files when CMake configures the project
file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
add_library(gameplay MODULE ${GAME_SOURCES})
target_include_directories(gameplay PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(gameplay PRIVATE EngineSDK::engine_core)

# Keep the generated module in the build directory with a predictable base name
set_target_properties(gameplay PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_options(gameplay PRIVATE "LINKER:--no-undefined")
endif()

# The project builder reads this filename instead of guessing the platform extension.
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/gameplay-library.txt"
     CONTENT "$<TARGET_FILE_NAME:gameplay>\n")

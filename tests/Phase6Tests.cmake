# Link the actual reusable engine for the new integration-facing tests
add_executable(phase6_tests
    core/test_engine_session.cpp
    core/test_project_creator.cpp
    core/test_project_lock.cpp
    core/test_game_module.cpp
    platform/test_process.cpp
)
target_link_libraries(phase6_tests PRIVATE GTest::gtest_main engine_core)
target_include_directories(phase6_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
add_dependencies(phase6_tests game_engine)

if(ENGINE_EDITOR)
    target_sources(phase6_tests PRIVATE editor/test_project_preferences.cpp)
endif()

add_executable(phase6_process_fixture fixtures/process/process_fixture.cpp)
target_link_libraries(phase6_process_fixture PRIVATE engine_core)
# Separate executable directory deliberately has no packaged project templates
set_target_properties(phase6_process_fixture PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/phase6-fixtures")
if(WIN32)
    add_custom_command(TARGET phase6_process_fixture POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:engine_core>" "$<TARGET_FILE:SDL3::SDL3>"
            "$<TARGET_FILE_DIR:phase6_process_fixture>"
        VERBATIM)
endif()
add_dependencies(phase6_tests phase6_process_fixture)
target_compile_definitions(phase6_tests PRIVATE
    PHASE6_PROCESS_FIXTURE="$<TARGET_FILE:phase6_process_fixture>")

function(add_gameplay_fixture name)
    add_library(phase6_module_${name} MODULE fixtures/gameplay_modules/module_fixture.cpp)
    target_link_libraries(phase6_module_${name} PRIVATE engine_core)
    if(ARGN)
        target_compile_definitions(phase6_module_${name} PRIVATE ${ARGN})
    endif()
    string(TOUPPER "${name}" upper_name)
    target_compile_definitions(phase6_tests PRIVATE
        PHASE6_MODULE_${upper_name}="$<TARGET_FILE:phase6_module_${name}>")
    add_dependencies(phase6_tests phase6_module_${name})
endfunction()

add_gameplay_fixture(valid)
add_gameplay_fixture(no_create OMIT_CREATE)
add_gameplay_fixture(no_destroy OMIT_DESTROY)
add_gameplay_fixture(no_version OMIT_VERSION)
add_gameplay_fixture(bad_version BAD_VERSION)
add_gameplay_fixture(null_game NULL_GAME)

gtest_discover_tests(phase6_tests
    DISCOVERY_MODE PRE_TEST
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:phase6_tests>"
    PROPERTIES TIMEOUT 30)

# The builder currently supports single-config toolchains only
if(NOT CMAKE_CONFIGURATION_TYPES)
    # Keep the test root short for nested CMake compiler probes on Windows.
    # The script adds a unique project folder with a space in its name.
    add_test(NAME Phase6GameplayBuildIntegration
        COMMAND ${CMAKE_COMMAND}
            "-DENGINE=$<TARGET_FILE:game_engine>"
            "-DMODULE_CHECK=$<TARGET_FILE:module_check>"
            "-DTEST_ROOT=${CMAKE_BINARY_DIR}/it"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/core/test_project_builder.cmake")
    add_dependencies(phase6_tests module_check)
    set_tests_properties(Phase6GameplayBuildIntegration PROPERTIES
        LABELS integration TIMEOUT 300)
endif()

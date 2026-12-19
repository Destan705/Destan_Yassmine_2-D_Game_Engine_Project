# Build reusable engine code separately from the games that use it
add_library(engine_core SHARED
    core/engine.cpp
    core/project_config.cpp
    core/project_creator.cpp
    core/project_builder.cpp
    core/project_lock.cpp
    core/game_module.cpp
    platform/input.cpp
    platform/process.cpp
    platform/platform.cpp
    platform/logger.cpp
    rendering/renderer.cpp
    ecs/component.cpp
    ecs/entity.cpp
    ecs/sprite_component.cpp
    ecs/animation_component.cpp
    ecs/collider_component.cpp
    ecs/collider_system.cpp
    events/event_dispatcher.cpp
    scene/scene.cpp
    scene/scene_manager.cpp
    scene/scene_serializer.cpp
    scene/scene_path.cpp
    assets/asset_manager.cpp
    audio/audio_service.cpp
    gameplay/behavior_registry.cpp
    gameplay/behavior_component.cpp
    gameplay/collision_events.cpp
    gameplay/keyboard_move.cpp
)

# Consumers need the engine headers and their dependency headers
target_include_directories(engine_core PUBLIC ${ENGINE_INCLUDE_DIRS})
target_link_libraries(engine_core PUBLIC SDL3::SDL3 nlohmann_json::nlohmann_json)
target_compile_features(engine_core PUBLIC cxx_std_20)

# Export the engine symbols for Windows consumers
if(MINGW)
    target_link_options(engine_core PRIVATE "LINKER:--export-all-symbols")
elseif(WIN32)
    set_target_properties(engine_core PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

if(ENGINE_EDITOR)
    target_compile_definitions(engine_core PUBLIC ENGINE_EDITOR)
    target_compile_definitions(engine_core PRIVATE ENGINE_EDITOR_ASSET_ROOT="${PROJECT_SOURCE_DIR}/assets")
    find_package(Threads REQUIRED)
    target_link_libraries(engine_core PRIVATE imgui_lib Threads::Threads)
    target_sources(engine_core PRIVATE
        editor/editor.cpp
        editor/project_selector.cpp
        editor/build_screen.cpp
        editor/project_preferences.cpp
        editor/editor_theme.cpp
        editor/editor_layout.cpp
        editor/editor_state.cpp
        editor/editor_actions.cpp
        editor/inspector_panel.cpp
        editor/hierarchy_panel.cpp
        editor/scene_file_panel.cpp
        editor/collider_overlay.cpp
        editor/log_buffer.cpp
        editor/console_panel.cpp
        editor/console_commands.cpp
        editor/engine_stats.cpp
        editor/stats_panel.cpp
        editor/play_session.cpp
    )
    target_include_directories(engine_core PUBLIC ${PROJECT_SOURCE_DIR}/include/editor)
endif()

# Sample games depend on the engine, never the other way around
add_library(sample_games STATIC
    demo/sample/coin_game.cpp
    demo/sample/coin_behavior.cpp
    demo/phase3_demo_game.cpp
    demo/trigger_sound.cpp
)
target_include_directories(sample_games PUBLIC
    ${PROJECT_SOURCE_DIR}/include/demo
    ${PROJECT_SOURCE_DIR}/include/demo/sample
)
target_link_libraries(sample_games PUBLIC engine_core)

# The launcher selects either built-in or independent gameplay
add_executable(game_engine main.cpp)
target_link_libraries(game_engine PRIVATE engine_core sample_games)

if(WIN32)
    add_custom_command(TARGET game_engine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3::SDL3>
                $<TARGET_FILE_DIR:game_engine>)
endif()

add_custom_command(TARGET game_engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${PROJECT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:game_engine>/assets"
    VERBATIM)

# Keep starter files next to the executable and refresh them on every launcher build
add_custom_target(project_templates ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:game_engine>/templates/game_project"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${PROJECT_SOURCE_DIR}/templates/game_project"
            "$<TARGET_FILE_DIR:game_engine>/templates/game_project"
    VERBATIM)
add_dependencies(game_engine project_templates)

# Editor fonts live beside the launcher, independently of the selected game.
if(ENGINE_EDITOR)
    add_custom_target(editor_fonts ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${PROJECT_SOURCE_DIR}/editor_resources/fonts"
                "$<TARGET_FILE_DIR:game_engine>/editor_resources/fonts"
        VERBATIM)
    add_dependencies(game_engine editor_fonts)
endif()

# Manual loader check uses internal engine headers, not the public gameplay SDK
add_executable(module_check EXCLUDE_FROM_ALL ../examples/sdk_game/module_check.cpp)
target_link_libraries(module_check PRIVATE engine_core)
if(WIN32)
    add_custom_command(TARGET module_check POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:module_check>)
endif()

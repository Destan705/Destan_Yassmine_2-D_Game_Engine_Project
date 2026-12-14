# Keep the gameplay SDK independent of the editor and third-party UI headers
set(SDK_HEADERS
    core/game_app.h
    core/gameplay_api.h
    ecs/component.h
    ecs/entity.h
    ecs/transform_component.h
    ecs/sprite_component.h
    ecs/animation_component.h
    ecs/collider_component.h
    ecs/collider_system.h
    gameplay/behavior.h
    gameplay/behavior_component.h
    gameplay/behavior_registry.h
    gameplay/collision_events.h
    gameplay/keyboard_move.h
    scene/scene.h
    scene/scene_manager.h
    scene/scene_serializer.h
    events/event_dispatcher.h
    rendering/rendertypes.h
    rendering/render_api.h
    assets/asset_manager.h
    audio/audio_service.h
    platform/input.h
    platform/logger.h
)
list(TRANSFORM SDK_HEADERS PREPEND "${PROJECT_SOURCE_DIR}/include/")

# Multi-config generators produce a separate SDK for each configuration
set(SDK_DIR "${CMAKE_BINARY_DIR}/sdk")
set(SDK_BUILD_ROOT_UP "../..")
set(SDK_CONFIG_SUBDIR "")
if(CMAKE_CONFIGURATION_TYPES)
    set(SDK_DIR "${SDK_DIR}/$<CONFIG>")
    set(SDK_BUILD_ROOT_UP "../../..")
    set(SDK_CONFIG_SUBDIR "$<CONFIG>/")
endif()
if(WIN32)
    set(SDK_RUNTIME_SUBDIR "bin/${SDK_CONFIG_SUBDIR}")
else()
    set(SDK_RUNTIME_SUBDIR "lib/${SDK_CONFIG_SUBDIR}")
endif()

# Configure build information first, then resolve the actual library filenames
configure_file("${PROJECT_SOURCE_DIR}/cmake/EngineSDKConfig.cmake.in"
               "${CMAKE_CURRENT_BINARY_DIR}/EngineSDKConfig.cmake.tmp" @ONLY)
file(GENERATE OUTPUT "${SDK_DIR}/cmake/EngineSDKConfig.cmake"
     INPUT "${CMAKE_CURRENT_BINARY_DIR}/EngineSDKConfig.cmake.tmp")

# Copy current public headers on every build so header edits reach the SDK
add_custom_target(engine_sdk ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${SDK_DIR}/include"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SDK_HEADERS} "${SDK_DIR}/include"
    DEPENDS engine_core
    VERBATIM
)

# Building just the launcher should also prepare the SDK
add_dependencies(game_engine engine_sdk)

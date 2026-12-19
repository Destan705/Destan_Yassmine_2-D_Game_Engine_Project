#include "engine.h"

#include "audio_service.h"
#include "collider_system.h"
#include "collision_events.h"
#include "event_dispatcher.h"
#include "behavior_registry.h"
#include "game_app.h"
#include "input.h"
#include "logger.h"
#include "platform.h"
#include "scene_manager.h"
#include "scene_serializer.h"
#include "project_config.h"
#include "scene_path.h"

#ifdef ENGINE_EDITOR
#include "asset_manager.h"
#include "editor_actions.h"
#include "editor_state.h"
#include "engine_stats.h"
#include "play_session.h"
#include "scene_file_panel.h"
#endif

#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>

void renderEngineFrame(SceneManager& sceneManager) {
    renderPlatform(sceneManager.getActiveScene());
}

#ifdef ENGINE_EDITOR
bool processSceneFileCommand(
    const SceneFileCommand& command,
    SceneManager& sceneManager,
    SceneSerializer& sceneSerializer,
    AssetManager& assetManager,
    EditorState& editorState,
    const std::filesystem::path& assetRoot,
    bool& buildRequested
) {
    SceneRequestResult result{
        SceneRequestStatus::Rejected,
        "Unknown scene file command"
    };

    switch (command.type) {
        case SceneFileCommandType::None:
            return false;

        case SceneFileCommandType::Build:
            result = requestBuild(editorState);
            break;

        case SceneFileCommandType::Create:
            result = requestNewScene(sceneManager, sceneSerializer, assetManager,
                                     editorState, assetRoot, command.path);
            break;

        case SceneFileCommandType::Replace:
        case SceneFileCommandType::CancelReplace:
            result = resolveOverwrite(sceneManager, sceneSerializer, assetManager,
                                      editorState, assetRoot, command.type == SceneFileCommandType::Replace);
            break;

        case SceneFileCommandType::Open:
            result = requestOpen(sceneManager, sceneSerializer, assetManager,
                                 editorState, assetRoot, command.path);
            break;

        case SceneFileCommandType::Save: {
            SceneFileResult saveResult = saveScene(
                sceneManager, sceneSerializer, assetManager, editorState, assetRoot
            );
            setSceneFileFeedback(saveResult.message);
            return false;
        }

        case SceneFileCommandType::SaveAs: {
            SceneFileResult saveResult = saveSceneAs(
                sceneManager, sceneSerializer, assetManager, editorState,
                assetRoot, command.path
            );
            setSceneFileFeedback(saveResult.message);
            return false;
        }

        case SceneFileCommandType::ConfirmSave:
            result = resolveUnsavedChanges(
                sceneManager, sceneSerializer, assetManager, editorState,
                assetRoot, UnsavedChangesChoice::Save
            );
            break;

        case SceneFileCommandType::ConfirmDiscard:
            result = resolveUnsavedChanges(
                sceneManager, sceneSerializer, assetManager, editorState,
                assetRoot, UnsavedChangesChoice::Discard
            );
            break;

        case SceneFileCommandType::ConfirmCancel:
            result = resolveUnsavedChanges(
                sceneManager, sceneSerializer, assetManager, editorState,
                assetRoot, UnsavedChangesChoice::Cancel
            );
            break;

        case SceneFileCommandType::ProvideSavePath:
            result = provideSavePath(
                sceneManager, sceneSerializer, assetManager, editorState,
                assetRoot, command.path
            );
            break;
    }

    setSceneFileFeedback(result.message);
    buildRequested = result.status == SceneRequestStatus::ReadyToBuild;
    return buildRequested || result.status == SceneRequestStatus::ReadyToClose;
}
#endif

void engine() {
    GameApp gameApp;
    engine(gameApp);
}

bool engine(GameApp& gameApp, const std::filesystem::path& projectRoot, EngineSession* session) {
    if (session) {
        session->buildRequested = false;
        session->errorMessage.clear();
    }
    bool success = false;

    try {
        std::filesystem::path assetRoot;
        std::filesystem::path configPath;

        if (projectRoot.empty()) {
            assetRoot = getAssetRootPath();
            configPath = assetRoot / "project.json";
        } else {
            if (!std::filesystem::is_directory(projectRoot)) {
                throw std::runtime_error("Project directory does not exist: " + projectRoot.string());
            }

            // Turn relative paths into absolute paths so all systems use the same location
            const auto selectedRoot = std::filesystem::canonical(projectRoot);
            assetRoot = selectedRoot / "assets";
            configPath = selectedRoot / "project.json";
        }

        // Validate the project and its startup scene before opening a window
        ProjectConfig projectConfig = loadProjectConfig(assetRoot, configPath);
        assetRoot = std::filesystem::canonical(assetRoot);
#ifdef ENGINE_EDITOR
        // A rebuild resumes the saved scene without changing project.json's startup scene
        if (session && session->scenePath && !projectRoot.empty()) {
            projectConfig.startupScene = normalizeScenePath(session->scenePath->generic_string());
        }
#endif
        logMessage(logger_level::Info, "Project configuration: " + configPath.string());
        logMessage(logger_level::Info, "Project assets: " + assetRoot.string());

        bool running = initializePlatform(assetRoot);
        if (!running) {
            logMessage(logger_level::Error, "Error occurred while initializing engine");
            if (session) {
                session->errorMessage = "Error occurred while initializing engine";
            }
            return false;
        }

        initializeInput();

        {
            // Keep all engine systems alive until the main loop finishes.
            AudioService audioService(assetRoot);
            EventDispatcher eventDispatcher;
            ColliderSystem colliderSystem;
            CollisionEventSystem collisionEventSystem; 
            SceneManager sceneManager(eventDispatcher);

            BehaviorRegistry behaviorRegistry;
            gameApp.registerBehaviors(behaviorRegistry);

            SceneSerializer sceneSerializer(behaviorRegistry);

#ifdef ENGINE_EDITOR
            EditorState editorState;
            editorState.setBuildAvailable(session && !projectRoot.empty() &&
                std::filesystem::is_regular_file(configPath.parent_path() / "CMakeLists.txt"));
            EngineStats engineStats;
            bool hasPreviousFrame = false;
            // Declared after the scene manager and audio so a running copy is
            // cleaned up before the systems it uses.
            PlaySession playSession;
#endif

            std::unique_ptr<Scene> loadedScene = sceneSerializer.load(resolveScenePath(assetRoot, projectConfig.startupScene.generic_string()), getPlatformAssetManager());

            sceneManager.setActiveScene(std::move(loadedScene));
            collisionEventSystem.reset();

#ifndef ENGINE_EDITOR
            const std::filesystem::path parentPath = projectConfig.startupScene.parent_path();
            const std::string stem = projectConfig.startupScene.stem().string();
            const std::string extension = projectConfig.startupScene.extension().string();

            const std::filesystem::path relativeSavedScenePath = parentPath / (stem + "-saved" + extension);

            const std::filesystem::path savedScenePath = resolveScenePath(assetRoot, relativeSavedScenePath.generic_string());
#endif

#ifdef ENGINE_EDITOR
            editorState.onSceneReplaced();
            editorState.setCurrentScenePath(projectConfig.startupScene);
            editorState.clearDirty();
#endif
            gameApp.onStart(audioService);
            
            sceneManager.update(0.0f);

            gameApp.onSceneChanged(sceneManager.getActiveScene(), projectConfig.startupScene);

            auto prevTime = std::chrono::steady_clock::now();

            while (running) {
                const auto currentTime = std::chrono::steady_clock::now();

                const bool keepRunning = processPlatformEvents();
                if (!keepRunning) {
#ifdef ENGINE_EDITOR
                    if (editorState.getPendingAction() == PendingSceneAction::None &&
                        !isStandaloneSaveRequested()) {
                        SceneRequestResult closeResult = requestClose(editorState);
                        setSceneFileFeedback(closeResult.message);

                        if (closeResult.status == SceneRequestStatus::ReadyToClose) {
                            break;
                        }
                    }
#else
                    break;
#endif
                }

#ifdef ENGINE_EDITOR
                // Swap scenes before taking any references for this frame.
                const PlaySessionChange playChange = playSession.sync(
                    sceneManager, sceneSerializer, getPlatformAssetManager(), editorState);
                if (playChange == PlaySessionChange::Started ||
                    playChange == PlaySessionChange::Stopped) {
                    // IDs can repeat across scenes. Old pairs would produce spurious Stay or Exit events.
                    collisionEventSystem.reset();
                    audioService.stop();
                    sceneManager.update(0.0f);
                    const auto scenePath = editorState.getCurrentScenePath();
                    gameApp.onSceneChanged(sceneManager.getActiveScene(),
                                           scenePath.value_or(std::filesystem::path{}));
                    editorState.setCollisions({});
                }
#endif

                beginEditorFrame();

                // Keep measuring while paused so Resume cannot apply the entire pause as one update.
                const double elapsedSeconds =
                    std::chrono::duration<double>(currentTime - prevTime).count();
                const float deltaTime = static_cast<float>(elapsedSeconds);

#ifdef ENGINE_EDITOR
                if (hasPreviousFrame) {
                    engineStats.recordFrame(elapsedSeconds);
                }
                hasPreviousFrame = true;
                const bool simulate = editorState.isSimulating();
#else
                const bool simulate = true;
#endif

                if (simulate) {
                    gameApp.onUpdate(sceneManager.getActiveScene(), deltaTime);
                    sceneManager.update(deltaTime);
                }

#ifdef ENGINE_EDITOR
                // Build editor panels before the collision snapshot so
                // Inspector changes appear in the current frame.
                const SceneFileCommand sceneFileCommand = drawEditorPanels(sceneManager.getActiveScene(), editorState, behaviorRegistry);
#endif

                const auto collisionPairs = colliderSystem.detectCollisions(
                    sceneManager.getActiveScene()
                );
                if (simulate) {
                    std::vector<CollisionEvent> collisionEvents = collisionEventSystem.update(collisionPairs);
                    dispatchCollisionEvents(sceneManager.getActiveScene(), collisionEvents);
                    gameApp.onCollisionEvents(collisionEvents, sceneManager.getActiveScene());
                }

                // Callbacks can request removal. Finish dispatching both sides before erasing anything.
                sceneManager.getActiveScene().applyPendingRemovals();

#ifdef ENGINE_EDITOR
                // Recompute for the overlay after removals without dispatching events a second time.
                std::vector<ColliderSystem::CollisionPair> displayCollisionPairs = colliderSystem.detectCollisions(sceneManager.getActiveScene());
                editorState.setCollisions(displayCollisionPairs);

                StatsSnapshot stats;
                stats.fps = engineStats.getFPS();
                stats.averageFrameTimeMs = engineStats.getAverageFrameTimeMs();
                stats.entityCount =
                    sceneManager.getActiveScene().getEntities().size();
                stats.validColliderCount = colliderSystem.getValidColliderCount(
                    sceneManager.getActiveScene()
                );
                stats.overlapPairCount = displayCollisionPairs.size();
                stats.cachedTextureCount =
                    getPlatformAssetManager().getCachedTextureCount();

                // renderPlatform fills spriteDrawCount after drawing the scene.
                renderPlatform(sceneManager.getActiveScene(), editorState, stats);

                // Apply editor deletions before a save requested in the same frame.
                if (auto deleteId = editorState.takePendingDelete()) {
                    if (sceneManager.getActiveScene().removeEntity(*deleteId)) {
                        if (editorState.getSelectedId() == deleteId) {
                            editorState.unselect();
                        }
                        editorState.markDirty();
                    }
                }

                const std::uint64_t previousGeneration =
                    editorState.getSceneGeneration();

                bool buildRequested = false;
                if (processSceneFileCommand(
                        sceneFileCommand, sceneManager, sceneSerializer,
                        getPlatformAssetManager(), editorState, assetRoot, buildRequested)) {
                    if (session && buildRequested) {
                        session->scenePath = editorState.getCurrentScenePath();
                        session->buildRequested = true;
                    }
                    break;
                }

                if (previousGeneration != editorState.getSceneGeneration()) {
                    collisionEventSystem.reset();
                    auto scenePath = editorState.getCurrentScenePath();
                    if (scenePath.has_value()){
                        gameApp.onSceneChanged(sceneManager.getActiveScene(), scenePath.value());
                    }
                    editorState.setCollisions({});
                }
#else
                renderEngineFrame(sceneManager);    

                if (wasKeyPressed(Key::F5)) {
                    try {
                        sceneSerializer.save(
                            sceneManager.getActiveScene(), savedScenePath,
                            getPlatformAssetManager()
                        );
                        logMessage(logger_level::Info,
                                   "Scene saved to: " + savedScenePath.string());
                    } catch (const std::exception& e) {
                        logMessage(logger_level::Error,
                                   std::string("Failed to save Scene: ") + e.what());
                    }
                }

                if (wasKeyPressed(Key::F9)) {
                    try {
                        if (!std::filesystem::exists(savedScenePath)) {
                            logMessage(logger_level::Warning,
                                       "No saved Scene found. Press F5 first.");
                        } else {
                            auto newScene = sceneSerializer.load(
                                savedScenePath, getPlatformAssetManager()
                            );
                            sceneManager.setActiveScene(std::move(newScene));
                            collisionEventSystem.reset();
                            sceneManager.update(0.0f);
                             gameApp.onSceneChanged(sceneManager.getActiveScene(), relativeSavedScenePath);
                            logMessage(logger_level::Info,
                                       "Scene reloaded successfully!");
                        }
                    } catch (const std::exception& e) {
                        logMessage(logger_level::Error,
                                   std::string("Failed to reload Scene: ") +
                                       e.what());
                    }
                }
#endif

#ifdef ENGINE_EDITOR
                // Ignore playback shortcuts while the user is resolving a file operation.
                if (wasShortcutPressed(Key::F1) &&
                    editorState.getPendingAction() == PendingSceneAction::None &&
                    !isStandaloneSaveRequested()) {
                    editorState.togglePlayPause();
                }
#endif

                prevTime = currentTime;
            }
        }
        // Engine systems are destroyed before SDL shuts down.
        success = true;
    } catch (const std::exception& e) {
        if (session) {
            session->errorMessage = std::string("Engine error: ") + e.what();
        }
        logMessage(logger_level::Error,
                   std::string("Engine error: ") + e.what());
    } catch (...) {
        if (session) {
            session->errorMessage = "An unknown error occurred in the engine";
        }
        logMessage(logger_level::Error,
                   "An unknown error occurred in the engine");
    }

    shutdownPlatform();
    return success;
}

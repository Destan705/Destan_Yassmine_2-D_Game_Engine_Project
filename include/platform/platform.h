#pragma once

#include "rendertypes.h"
#include "scene.h"
#include <filesystem>

#ifdef ENGINE_EDITOR
#include "editor_state.h"
#include "scene_file_panel.h"
#include "engine_stats.h"
#include <string>
#endif

class Renderer;
class AssetManager;
class BehaviorRegistry;

bool initializePlatform(const std::filesystem::path& assetRoot = {});
void shutdownPlatform();
void renderPlatform(Scene& scene);
textureHandle loadPlatformTexture(const char* filePath);
std::filesystem::path getAssetRootPath();
AssetManager& getPlatformAssetManager();
void beginEditorFrame();

#ifdef ENGINE_EDITOR

SceneFileCommand drawEditorPanels(Scene& scene, EditorState& editorState, const BehaviorRegistry& behaviorRegistry);
void setSceneFileFeedback(const std::string& message);
bool isStandaloneSaveRequested();
void renderPlatform(Scene& scene, const EditorState& editorState, StatsSnapshot stats);

#endif
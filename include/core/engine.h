#pragma once

#include "scene_manager.h"
#include <filesystem>
#include <optional>
#include <string>

class GameApp;

// The launcher uses this to reopen the same scene after rebuilding gameplay
struct EngineSession {
    std::optional<std::filesystem::path> scenePath;
    bool buildRequested = false;
    std::string errorMessage;
};

void renderEngineFrame(SceneManager& sceneManager);

void engine();

// An empty project path uses the built-in sample
bool engine(GameApp&, const std::filesystem::path& projectRoot = {}, EngineSession* session = nullptr);

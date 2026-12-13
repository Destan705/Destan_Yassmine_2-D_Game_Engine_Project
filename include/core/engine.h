#pragma once

#include "scene_manager.h"
#include <filesystem>

class GameApp;

void renderEngineFrame(SceneManager& sceneManager);

void engine();

// An empty project path uses the built-in sample
bool engine(GameApp&, const std::filesystem::path& projectRoot = {});

#pragma once

#include <filesystem>

enum class BuildScreenChoice {
    BackToProjects,
    OpenProject
};

// Run a build without keeping an engine session or project lock alive
BuildScreenChoice showBuildScreen(const std::filesystem::path& projectRoot);

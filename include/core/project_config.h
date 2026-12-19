#pragma once

#include <filesystem>
#include <optional>

struct ProjectConfig {
    int version;
    std::filesystem::path startupScene;
    // Resolved absolute path when the project has a gameplay library
    std::optional<std::filesystem::path> gameplayLibrary = std::nullopt;
};

ProjectConfig loadProjectConfig(std::filesystem::path assetRoot);
ProjectConfig loadProjectConfig(const std::filesystem::path& assetRoot,
                                const std::filesystem::path& configPath,
                                bool requireGameplayLibrary = true);

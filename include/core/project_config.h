#pragma once

#include <filesystem>

struct ProjectConfig {
    int version;
    std::filesystem::path startupScene;
};

ProjectConfig loadProjectConfig(std::filesystem::path assetRoot);
ProjectConfig loadProjectConfig(const std::filesystem::path& assetRoot,
                                const std::filesystem::path& configPath);

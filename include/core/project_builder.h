#pragma once

#include <filesystem>
#include <string>

struct BuildResult {
    bool success = false;
    std::string message;
    std::string output;
    std::filesystem::path libraryPath;
};

// Build gameplay and publish its path only after the new module is validated
BuildResult buildProject(const std::filesystem::path& projectRoot);

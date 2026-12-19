#pragma once

#include <filesystem>
#include <optional>
#include <string>

struct ProjectSelection {
    std::filesystem::path root;
    bool build = false;
};

// An empty selected root means sample game; nullopt means exit
std::optional<ProjectSelection> selectProject(const std::filesystem::path& preferredProject = {},
                                              const std::string& feedback = {});

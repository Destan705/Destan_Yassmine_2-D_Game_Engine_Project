#pragma once

#include <filesystem>
#include <vector>

struct ProjectPreferences {
    std::vector<std::filesystem::path> recentProjects;
    std::filesystem::path lastCreateDirectory;
    std::filesystem::path lastOpenDirectory;
};

// The preference file lives outside the engine and the user's projects
std::filesystem::path getProjectPreferencesPath();
ProjectPreferences loadPreferences(const std::filesystem::path& filePath);
void savePreferences(const ProjectPreferences& preferences, const std::filesystem::path& filePath);

// Keep the five most recently selected projects, newest first
void addRecentProject(ProjectPreferences& preferences, std::filesystem::path projectRoot);
void removeRecentProject(ProjectPreferences& preferences, std::filesystem::path projectRoot);

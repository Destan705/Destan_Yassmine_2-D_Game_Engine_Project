#include "project_preferences.h"

#include <SDL3/SDL.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>

using json = nlohmann::json;

namespace {

constexpr std::size_t maxRecentProjects = 5;

// JSON and SDL use UTF-8, including on Windows
std::string pathText(const std::filesystem::path& path) {
    const auto text = path.generic_u8string();
    return std::string(text.begin(), text.end());
}

bool sameProject(const std::filesystem::path& first, const std::filesystem::path& second) {
    if (first == second) {
        return true;
    }

    // Also catch different spellings of the same directory when it still exists
    std::error_code error;
    return std::filesystem::equivalent(first, second, error) && !error;
}

std::filesystem::path readPath(const json& value) {
    const auto path = std::filesystem::u8path(value.get<std::string>());
    if (!path.empty() && !path.is_absolute()) {
        throw std::runtime_error("Preference paths must be absolute");
    }
    return path;
}

}

std::filesystem::path getProjectPreferencesPath() {
    // SDL chooses the writable app data directory for the current OS
    std::unique_ptr<char, decltype(&SDL_free)> directory(
        SDL_GetPrefPath("DestanAndYassmine", "2DGameEngine"), SDL_free);
    if (directory == nullptr) {
        throw std::runtime_error(std::string("Could not locate project preferences: ") + SDL_GetError());
    }
    return std::filesystem::u8path(directory.get()) / "project_preferences.json";
}

ProjectPreferences loadPreferences(const std::filesystem::path& filePath) {
    ProjectPreferences preferences;

    // The first launch has no saved history yet
    if (!std::filesystem::exists(filePath)) {
        return preferences;
    }

    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open project preferences");
    }

    const json data = json::parse(file);
    if (!data.is_object()) {
        throw std::runtime_error("Project preferences must be a JSON object");
    }

    if (data.contains("lastCreateDirectory")) {
        preferences.lastCreateDirectory = readPath(data.at("lastCreateDirectory"));
    }
    if (data.contains("lastOpenDirectory")) {
        preferences.lastOpenDirectory = readPath(data.at("lastOpenDirectory"));
    }

    if (data.contains("recentProjects")) {
        const auto& recent = data.at("recentProjects");
        if (!recent.is_array()) {
            throw std::runtime_error("Recent projects must be a JSON array");
        }

        // Read in saved order and keep missing projects so the user can remove them
        for (const auto& value : recent) {
            const auto path = readPath(value);
            if (path.empty()) {
                throw std::runtime_error("Recent project path cannot be empty");
            }
            const auto duplicate = std::find_if(preferences.recentProjects.begin(),
                preferences.recentProjects.end(), [&](const auto& existing) {
                    return sameProject(existing, path);
                });
            if (duplicate == preferences.recentProjects.end() &&
                preferences.recentProjects.size() < maxRecentProjects) {
                preferences.recentProjects.push_back(path);
            }
        }
    }

    return preferences;
}

void savePreferences(const ProjectPreferences& preferences, const std::filesystem::path& filePath) {
    json recent = json::array();
    for (const auto& path : preferences.recentProjects) {
        if (recent.size() == maxRecentProjects) {
            break;
        }
        recent.push_back(pathText(path));
    }

    const json data = {
        {"recentProjects", recent},
        {"lastCreateDirectory", pathText(preferences.lastCreateDirectory)},
        {"lastOpenDirectory", pathText(preferences.lastOpenDirectory)}
    };

    // Write a temporary file first so a failed write doesn't damage saved history
    auto tempPath = filePath;
    tempPath += ".tmp";
    try {
        std::ofstream file(tempPath, std::ios::trunc);
        if (!file.is_open()) {
            throw std::runtime_error("Could not write project preferences");
        }
        file << data.dump(4) << '\n';
        file.close();
        if (!file) {
            throw std::runtime_error("Could not finish writing project preferences");
        }
        std::filesystem::rename(tempPath, filePath);
    } catch (...) {
        std::error_code error;
        std::filesystem::remove(tempPath, error);
        throw;
    }
}

void addRecentProject(ProjectPreferences& preferences, std::filesystem::path projectRoot) {
    // Remove the old entry before moving this project to the front
    removeRecentProject(preferences, projectRoot);
    preferences.recentProjects.insert(preferences.recentProjects.begin(), projectRoot);

    // Only the history entry is removed, never the project directory
    if (preferences.recentProjects.size() > maxRecentProjects) {
        preferences.recentProjects.resize(maxRecentProjects);
    }
}

void removeRecentProject(ProjectPreferences& preferences, std::filesystem::path projectRoot) {
    auto& projects = preferences.recentProjects;
    projects.erase(std::remove_if(projects.begin(), projects.end(), [&](const auto& path) {
        return sameProject(path, projectRoot);
    }), projects.end());
}

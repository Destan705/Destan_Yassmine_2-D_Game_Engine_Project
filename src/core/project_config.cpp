#include "project_config.h"
#include "scene_path.h"

#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <stdexcept>


using json = nlohmann::json;

namespace {

// Gameplay paths are relative to project.json, not the assets directory
std::filesystem::path resolveGameplayLibrary(const std::filesystem::path& configPath,
                                             std::string relativePath, bool requireGameplayLibrary) {
    std::replace(relativePath.begin(), relativePath.end(), '\\', '/');
    if (relativePath.empty() || relativePath.find('\0') != std::string::npos ||
        relativePath.find(':') != std::string::npos) {
        throw std::invalid_argument("gameplayLibrary must be a nonempty relative path");
    }

    const std::filesystem::path path{std::u8string(relativePath.begin(), relativePath.end())};
    if (path.has_root_path()) {
        throw std::invalid_argument("gameplayLibrary cannot be an absolute or rooted path");
    }
    for (const auto& part : path) {
        if (part == "..") {
            throw std::invalid_argument("gameplayLibrary cannot contain .. traversal");
        }
    }

    const auto projectRoot = std::filesystem::canonical(
        std::filesystem::absolute(configPath).parent_path());
    const auto resolvedPath = std::filesystem::weakly_canonical(projectRoot / path);

    // Compare path components so a sibling directory cannot pass the containment check
    auto resolvedPart = resolvedPath.begin();
    for (const auto& rootPart : projectRoot) {
        if (resolvedPart == resolvedPath.end() || *resolvedPart != rootPart) {
            throw std::invalid_argument("gameplayLibrary escapes the project directory");
        }
        ++resolvedPart;
    }
    if (resolvedPart == resolvedPath.end() ||
        ((requireGameplayLibrary || std::filesystem::exists(resolvedPath)) &&
         !std::filesystem::is_regular_file(resolvedPath))) {
        throw std::runtime_error("Gameplay library does not exist or is not a file: " + resolvedPath.string());
    }

    return resolvedPath;
}

}

ProjectConfig loadProjectConfig(std::filesystem::path assetRoot) {
    // Keep the old layout working for our built-in samples
    return loadProjectConfig(assetRoot, assetRoot / "project.json");
}

ProjectConfig loadProjectConfig(const std::filesystem::path& assetRoot,
                                const std::filesystem::path& configPath,
                                bool requireGameplayLibrary) {
    // Make sure both locations exist before trying to load the scene
    if (!std::filesystem::is_directory(assetRoot)) {
        throw std::runtime_error("Assets directory does not exist: " + assetRoot.string());
    }
    if (!std::filesystem::is_regular_file(configPath)) {
        throw std::runtime_error("Project configuration file does not exist: " + configPath.string());
    }

    try {
        std::ifstream readConfigFile(configPath);

        if (!readConfigFile.is_open()){
            throw std::runtime_error("Opening project configuration file was unsuccessful : " + configPath.string());
        }

        json jsonParse = json::parse(readConfigFile);

        if (!jsonParse.is_object()) {
            throw std::runtime_error("Invalid project configuration : " + configPath.string());
        }

        if (!jsonParse.contains("version") || !jsonParse["version"].is_number_integer() || jsonParse["version"] != 1) {
            throw std::runtime_error("Unsupported or missing version in: " + configPath.string());
        }

        if (!jsonParse.contains("startupScene") || !jsonParse["startupScene"].is_string() || jsonParse["startupScene"] == ""){
            throw std::runtime_error("Unsupported or missing startupScene in: " + configPath.string());
        }

        std::filesystem::path normalizedPath = normalizeScenePath(jsonParse["startupScene"].get<std::string>());

        std::filesystem::path resolvedPath = resolveScenePath(assetRoot, normalizedPath.generic_string());

        if (!std::filesystem::is_regular_file(resolvedPath)) {
            throw std::runtime_error("Startup scene file does not exist or is a directory : " + resolvedPath.string());
        }

        ProjectConfig config{jsonParse["version"].get<int>(), normalizedPath};
        if (jsonParse.contains("gameplayLibrary")) {
            if (!jsonParse["gameplayLibrary"].is_string()) {
                throw std::invalid_argument("gameplayLibrary must be a relative path string");
            }
            config.gameplayLibrary = resolveGameplayLibrary(
                configPath, jsonParse["gameplayLibrary"].get<std::string>(), requireGameplayLibrary);
        }

        return config;


    } catch (const json::exception& e) {
        throw std::runtime_error(std::string("Error while loading or parsing JSON : ") + e.what() + "\nConfig file path : " + configPath.string());
    }
}
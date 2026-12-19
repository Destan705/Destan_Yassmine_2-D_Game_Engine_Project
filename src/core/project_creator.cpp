#include "project_creator.h"
#include "project_config.h"

#include <SDL3/SDL.h>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

using json = nlohmann::json;

namespace {

// Write readable JSON and check that the entire file was saved
void writeJsonFile(const std::filesystem::path& filePath, const json& data) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        throw std::runtime_error("Could not create file: " + filePath.string());
    }

    file << data.dump(4) << '\n';
    file.close();

    if (!file) {
        throw std::runtime_error("Could not finish writing file: " + filePath.string());
    }
}

// Locate the packaged templates next to the engine executable
std::filesystem::path getTemplateRoot() {
    const char* basePath = SDL_GetBasePath();
    if (basePath == nullptr) {
        throw std::runtime_error("Could not locate project templates: " + std::string(SDL_GetError()));
    }

    const std::string path(basePath);
    return std::filesystem::path(std::u8string(path.begin(), path.end())) / "templates" / "game_project";
}

const std::filesystem::path templateFiles[] = {
    "CMakeLists.txt",
    "README.md",
    ".gitignore",
    "src/game.cpp",
    "src/behaviors/example_behavior.h",
    "src/behaviors/example_behavior.cpp"
};

}

void createProject(const std::filesystem::path& projectRoot) {
    if (projectRoot.empty()) {
        throw std::invalid_argument("Project directory cannot be empty");
    }

    // Resolve the path relative to the working directory if needed
    std::filesystem::path destination = std::filesystem::absolute(projectRoot);

    // Allow a trailing slash without treating the new folder as its own parent
    while (destination.has_relative_path() && destination.filename().empty()) {
        destination = destination.parent_path();
    }

    // Never create a project over an existing file, folder or symbolic link
    if (std::filesystem::exists(std::filesystem::symlink_status(destination))) {
        throw std::runtime_error("Project destination already exists: " + destination.string());
    }

    if (!std::filesystem::is_directory(destination.parent_path())) {
        throw std::runtime_error("Parent directory does not exist: " + destination.parent_path().string());
    }

    // Check the packaged starter files before creating a partial project
    const auto templateRoot = getTemplateRoot();
    for (const auto& file : templateFiles) {
        if (!std::filesystem::is_regular_file(templateRoot / file)) {
            throw std::runtime_error("Project template is missing: " + (templateRoot / file).string());
        }
    }

    // Only create the project root if it is still available
    if (!std::filesystem::create_directory(destination)) {
        throw std::runtime_error("Could not create project directory: " + destination.string());
    }

    // Create the default asset folders and gameplay source directories
    const std::filesystem::path assetRoot = destination / "assets";
    std::filesystem::create_directories(assetRoot / "scenes");
    std::filesystem::create_directories(assetRoot / "textures");
    std::filesystem::create_directories(assetRoot / "audio");
    std::filesystem::create_directories(destination / "src" / "behaviors");

    // Copy only the starter files and never overwrite a destination file
    for (const auto& file : templateFiles) {
        std::filesystem::copy_file(templateRoot / file, destination / file);
    }

    // Keep the starter scene empty so the user can build their own game
    const std::filesystem::path startupScene = "scenes/main.json";
    const json scene = {
        {"version", 2},
        {"name", "Main Scene"},
        {"entities", json::array()}
    };
    writeJsonFile(assetRoot / startupScene, scene);

    // The scene path is relative to assets, not to the project root
    const json config = {
        {"version", 1},
        {"startupScene", startupScene.generic_string()}
    };
    const std::filesystem::path configPath = destination / "project.json";
    writeJsonFile(configPath, config);

    // Reuse the existing loader to check that the new configuration is valid
    loadProjectConfig(assetRoot, configPath);
}

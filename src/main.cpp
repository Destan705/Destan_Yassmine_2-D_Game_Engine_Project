#include "engine.h"
#include "coin_game.h"
#include "game_app.h"
#include "game_module.h"
#include "project_config.h"
#include "project_creator.h"
#include "project_builder.h"
#include "project_lock.h"
#ifdef ENGINE_EDITOR
#include "project_selector.h"
#endif
#include <SDL3/SDL.h>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::filesystem::path projectRoot;

    // Creating a project only writes files, so we don't need to start SDL
    if (argc == 3 && std::string(argv[1]) == "--create-project" && argv[2][0] != '\0') {
        try {
            createProject(argv[2]);
            std::cout << "Project created: " << argv[2] << "\n";
            return 0;
        } catch (const std::exception& e) {
            std::cerr << "Could not create project: " << e.what() << "\n";
            return 1;
        }
    }

    // Build gameplay without opening the editor or starting the engine loop
    if (argc == 3 && std::string(argv[1]) == "--build-project" && argv[2][0] != '\0') {
        const auto result = buildProject(argv[2]);
        std::cout << result.output;
        if (!result.success) {
            std::cerr << "Could not build project: " << result.message << '\n';
            return 1;
        }
        std::cout << result.message << '\n';
        std::cout << "Gameplay library: " << result.libraryPath.string() << '\n';
        return 0;
    }

    // A supplied project path bypasses the startup screen
    if (argc == 3 && std::string(argv[1]) == "--project" && argv[2][0] != '\0') {
        projectRoot = argv[2];
    } else if (argc != 1) {
        std::cerr << "Usage: game_engine [--project <project directory> | --create-project <project directory> | --build-project <project directory>]\n";
        return 1;
    }

#ifdef ENGINE_EDITOR
    // Only developers opening the editor without arguments need the project selector
    if (argc == 1) {
        try {
            auto selectedProject = selectProject();
            if (!selectedProject.has_value()) {
                return 0;
            }
            projectRoot = *selectedProject;
        } catch (const std::exception& e) {
            std::cerr << "Could not open project selector: " << e.what() << "\n";
            return 1;
        }
    }
#endif

    try {
        // Keep the built-in sample separate from independent projects
        if (projectRoot.empty()) {
            CoinGame demoGame;
            return engine(demoGame, projectRoot) ? 0 : 1;
        }

        const auto selectedRoot = std::filesystem::canonical(projectRoot);
        // Keep this lock until the engine and its gameplay module are destroyed
        ProjectLock projectLock(selectedRoot);
        const auto config = loadProjectConfig(selectedRoot / "assets", selectedRoot / "project.json");
        if (config.gameplayLibrary.has_value()) {
            std::cout << "Loading gameplay library: " << config.gameplayLibrary->string() << '\n';
            // Keep the module alive until the engine has released all gameplay objects
            GameModule module(*config.gameplayLibrary);
            return engine(module.getGame(), selectedRoot) ? 0 : 1;
        }

        GameApp emptyGame;
        return engine(emptyGame, selectedRoot) ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << "Could not open project: " << e.what() << '\n';
        return 1;
    } catch (...) {
        std::cerr << "Could not open project: unknown error\n";
        return 1;
    }
}

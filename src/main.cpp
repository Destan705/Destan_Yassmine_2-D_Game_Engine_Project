#include "engine.h"
#include "coin_game.h"
#include "project_creator.h"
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

    // A supplied project path bypasses the startup screen
    if (argc == 3 && std::string(argv[1]) == "--project" && argv[2][0] != '\0') {
        projectRoot = argv[2];
    } else if (argc != 1) {
        std::cerr << "Usage: game_engine [--project <project directory> | --create-project <project directory>]\n";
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

    // Keep the coin game until we can load external gameplay code
    CoinGame demoGame;
    return engine(demoGame, projectRoot) ? 0 : 1;
}

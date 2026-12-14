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
#include "build_screen.h"
#endif
#include <SDL3/SDL.h>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

namespace {

// The lock and module are destroyed before the caller can start a new build
bool runProjectSession(const std::filesystem::path& projectRoot, EngineSession* session) {
    if (projectRoot.empty()) {
        CoinGame demoGame;
        return engine(demoGame, projectRoot, session);
    }
    const auto selectedRoot = std::filesystem::canonical(projectRoot);
    ProjectLock projectLock(selectedRoot);
    const auto config = loadProjectConfig(selectedRoot / "assets", selectedRoot / "project.json");
    if (config.gameplayLibrary.has_value()) {
        std::cout << "Loading gameplay library: " << config.gameplayLibrary->string() << '\n';
        GameModule module(*config.gameplayLibrary);
        return engine(module.getGame(), selectedRoot, session);
    }
    GameApp emptyGame;
    return engine(emptyGame, selectedRoot, session);
}

}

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
    bool chooseProject = argc == 1;
    bool allowSelectorRecovery = chooseProject;
    bool build = false;
    EngineSession session;
    std::string feedback;
    while (true) {
        try {
            if (chooseProject) {
                const auto selected = selectProject(projectRoot, feedback);
                if (!selected) {
                    return 0;
                }
                projectRoot = selected->root;
                build = selected->build;
                session = EngineSession{};
                feedback.clear();
                chooseProject = false;
            }
            if (build) {
                if (showBuildScreen(projectRoot) != BuildScreenChoice::OpenProject) {
                    chooseProject = true;
                    build = false;
                    continue;
                }
                build = false;
            }
            session.buildRequested = false;
            session.errorMessage.clear();
            // All engine resources and the project lock are gone when this returns
            const bool success = runProjectSession(projectRoot, &session);
            if (!success) {
                feedback = session.errorMessage.empty() ? "Could not start the engine session" : session.errorMessage;
                std::cerr << feedback << '\n';
                if (!allowSelectorRecovery) {
                    return 1;
                }
                chooseProject = true;
                continue;
            }
            if (!session.buildRequested) {
                return 0;
            }
            allowSelectorRecovery = true;
            build = true;
        } catch (const std::exception& e) {
            feedback = std::string("Could not open or build project: ") + e.what();
            std::cerr << feedback << '\n';
            if (chooseProject || !allowSelectorRecovery) {
                return 1;
            }
            chooseProject = true;
            build = false;
        } catch (...) {
            std::cerr << "Could not open or build project: unknown error\n";
            if (chooseProject || !allowSelectorRecovery) {
                return 1;
            }
            feedback = "Unknown project error";
            chooseProject = true;
            build = false;
        }
    }
#else
    try {
        return runProjectSession(projectRoot, nullptr) ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << "Could not open project: " << e.what() << '\n';
        return 1;
    } catch (...) {
        std::cerr << "Could not open project: unknown error\n";
        return 1;
    }
#endif
}

#include "engine.h"
#include "coin_game.h"
#include <SDL3/SDL.h>
#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    std::filesystem::path projectRoot;

    // No arguments means we still use our built-in sample project
    if (argc == 3 && std::string(argv[1]) == "--project" && argv[2][0] != '\0') {
        projectRoot = argv[2];
    } else if (argc != 1) {
        std::cerr << "Usage: game_engine [--project <project directory>]\n";
        return 1;
    }

    // Keep the coin game until we can load external gameplay code
    CoinGame demoGame;
    return engine(demoGame, projectRoot) ? 0 : 1;
}

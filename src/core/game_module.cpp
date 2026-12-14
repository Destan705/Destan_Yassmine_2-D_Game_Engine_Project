#include "game_module.h"
#include "game_app.h"

#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>

void GameModule::LibraryDeleter::operator()(SDL_SharedObject* library) const noexcept {
    SDL_UnloadObject(library);
}

GameModule::GameModule(const std::filesystem::path& libraryPath) {
    if (libraryPath.empty() || !std::filesystem::is_regular_file(libraryPath)) {
        throw std::runtime_error("Gameplay library does not exist: " + libraryPath.string());
    }

    // SDL expects an absolute UTF-8 path rather than a library search name
    const auto path = std::filesystem::canonical(libraryPath);
    const auto utf8Path = path.u8string();
    library.reset(SDL_LoadObject(reinterpret_cast<const char*>(utf8Path.c_str())));
    if (!library) {
        throw std::runtime_error("Could not load gameplay library: " + path.string() + ": " + SDL_GetError());
    }

    // Resolve both functions before creating anything so we always know how to clean up
    const auto createGame = reinterpret_cast<GameApp* (*)()>(SDL_LoadFunction(library.get(), "createGame"));
    if (!createGame) {
        throw std::runtime_error("Gameplay library is missing createGame: " + std::string(SDL_GetError()));
    }
    const auto destroyGame = reinterpret_cast<DestroyGame>(SDL_LoadFunction(library.get(), "destroyGame"));
    if (!destroyGame) {
        throw std::runtime_error("Gameplay library is missing destroyGame: " + std::string(SDL_GetError()));
    }

    // Let the library destroy its own object instead of deleting it in the engine
    game.get_deleter() = destroyGame;
    game.reset(createGame());
    if (!game) {
        throw std::runtime_error("Gameplay library returned a null GameApp");
    }
}

GameModule::~GameModule() = default;

GameApp& GameModule::getGame() const {
    return *game;
}

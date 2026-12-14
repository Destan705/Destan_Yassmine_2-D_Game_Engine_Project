#include "game_module.h"
#include "game_app.h"
#include "gameplay_api.h"

#include <SDL3/SDL.h>
#include <exception>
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

    // Check the API version before creating an object from external code
    const auto getGameplayApiVersion = reinterpret_cast<int (*)()>(
        SDL_LoadFunction(library.get(), "getGameplayApiVersion"));
    if (!getGameplayApiVersion) {
        throw std::runtime_error("Gameplay library is missing getGameplayApiVersion: " + std::string(SDL_GetError()));
    }

    int apiVersion;
    try {
        apiVersion = getGameplayApiVersion();
    } catch (const std::exception& e) {
        throw std::runtime_error("Could not read gameplay API version: " + std::string(e.what()));
    } catch (...) {
        throw std::runtime_error("Could not read gameplay API version: unknown error");
    }
    if (apiVersion != GAMEPLAY_API_VERSION) {
        throw std::runtime_error("Incompatible gameplay API version: expected " +
            std::to_string(GAMEPLAY_API_VERSION) + ", got " + std::to_string(apiVersion));
    }

    // Let the library destroy its own object instead of deleting it in the engine
    game.get_deleter() = destroyGame;
    try {
        game.reset(createGame());
    } catch (const std::exception& e) {
        // Translate module exceptions while their library is still loaded
        throw std::runtime_error("Could not create game: " + std::string(e.what()));
    } catch (...) {
        throw std::runtime_error("Could not create game: unknown error");
    }
    if (!game) {
        throw std::runtime_error("Gameplay library returned a null GameApp");
    }
}

GameModule::~GameModule() = default;

GameApp& GameModule::getGame() const {
    return *game;
}

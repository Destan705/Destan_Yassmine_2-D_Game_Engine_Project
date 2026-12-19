#pragma once

#include <filesystem>
#include <memory>

class GameApp;
struct SDL_SharedObject;

// Owns a gameplay library and the game instance created by that library
class GameModule {
public:
    explicit GameModule(const std::filesystem::path& libraryPath);
    ~GameModule();

    GameModule(const GameModule&) = delete;
    GameModule& operator=(const GameModule&) = delete;
    GameModule(GameModule&&) = delete;
    GameModule& operator=(GameModule&&) = delete;

    // The reference is valid only while this module is alive
    GameApp& getGame() const;

private:
    using DestroyGame = void (*)(GameApp*);

    struct LibraryDeleter {
        void operator()(SDL_SharedObject* library) const noexcept;
    };

    // Members are destroyed in reverse order, so the game dies before the library
    std::unique_ptr<SDL_SharedObject, LibraryDeleter> library;
    std::unique_ptr<GameApp, DestroyGame> game{nullptr, nullptr};
};

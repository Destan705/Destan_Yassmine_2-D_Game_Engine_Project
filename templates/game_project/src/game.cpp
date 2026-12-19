#include "game_app.h"
#include "gameplay_api.h"
#include "behavior_registry.h"
#include "behaviors/example_behavior.h"

#include <memory>

namespace {

class Game : public GameApp {
public:
    void registerBehaviors(BehaviorRegistry& registry) override {
        // Register your custom behaviors here so they appear in the editor
        registry.registerBehavior("ExampleMove", [] {
            return std::make_unique<ExampleMove>();
        });
    }
};

}

// Keep these entry points so the engine can load and release your game
#ifdef _WIN32
#define GAME_EXPORT __declspec(dllexport)
#else
#define GAME_EXPORT __attribute__((visibility("default")))
#endif

extern "C" GAME_EXPORT int getGameplayApiVersion() {
    return GAMEPLAY_API_VERSION;
}

extern "C" GAME_EXPORT GameApp* createGame() {
    return new Game();
}

extern "C" GAME_EXPORT void destroyGame(GameApp* game) {
    delete game;
}

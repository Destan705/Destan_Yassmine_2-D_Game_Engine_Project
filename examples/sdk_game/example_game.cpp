#include "game_app.h"
#include "gameplay_api.h"
#include "behavior.h"
#include "behavior_registry.h"
#include "entity.h"
#include "transform_component.h"
#include "input.h"
#include "logger.h"

#include <memory>

namespace {

class ExampleMove : public Behavior {
public:
    void start() override {
        logMessage(logger_level::Info, "ExampleMove started");
    }

    void update(float dt) override {
        Entity* entity = getOwner();
        if (entity == nullptr) {
            return;
        }

        auto* transform = entity->getComponent<TransformComponent>();
        if (transform == nullptr) {
            return;
        }

        // Use the engine's input state to move the entity
        if (isKeyHeld(Key::Right)) {
            transform->x += 100.0f * dt;
        }
        if (isKeyHeld(Key::Left)) {
            transform->x -= 100.0f * dt;
        }
    }
};

class ExampleGame : public GameApp {
public:
    void registerBehaviors(BehaviorRegistry& registry) override {
        registry.registerBehavior("ExampleMove", [] {
            return std::make_unique<ExampleMove>();
        });
    }
};

}

// Export the functions required by the engine gameplay loader
#ifdef _WIN32
#define GAME_EXPORT __declspec(dllexport)
#else
#define GAME_EXPORT __attribute__((visibility("default")))
#endif

extern "C" GAME_EXPORT int getGameplayApiVersion() {
    return GAMEPLAY_API_VERSION;
}

extern "C" GAME_EXPORT GameApp* createGame() {
    return new ExampleGame();
}

extern "C" GAME_EXPORT void destroyGame(GameApp* game) {
    delete game;
}

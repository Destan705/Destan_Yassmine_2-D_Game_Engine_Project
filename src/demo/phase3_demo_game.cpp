#include "phase3_demo_game.h"
#include "entity.h"
#include "scene.h"
#include "logger.h"
#include "keyboard_move.h"
#include "collision_events.h"
#include <memory>


void Phase3DemoGame::onStart(AudioService& audioService) {
    Phase3DemoGame::audioService = &audioService;
    testSoundId = audioService.loadWav("audio/test.wav");
}

void Phase3DemoGame::registerBehaviors(BehaviorRegistry& behaviorRegistry) {
    behaviorRegistry.registerBehavior("KeyboardMove", [] {
        return std::make_unique<KeyboardMove>(200.0f);
    });
} 

void Phase3DemoGame::onCollisionEvents(const std::vector<CollisionEvent>& events, Scene& scene) {
    Entity* player = nullptr;
    Entity* playerTrigger = nullptr;

    // Find the Player and Player Trigger.
    for (const auto& entity : scene.getEntities()) {
        if (entity->getName() == "Player" && player == nullptr) {
            player = entity.get();
        }

        if (entity->getName() == "Player Trigger" && playerTrigger == nullptr) {
            playerTrigger = entity.get();
        }

        if (player != nullptr && playerTrigger != nullptr) {
            break;
        }
    }

    if (player == nullptr || playerTrigger == nullptr || audioService == nullptr) {
        return;
    }

    // Process collision Enter events.
    for (const auto& event : events) {
        if (event.phase != CollisionPhase::Enter) {
            continue;
        }

        bool matchesForward = event.entityAId == player->getId() && event.entityBId == playerTrigger->getId();
        bool matchesReverse = event.entityBId == player->getId() && event.entityAId == playerTrigger->getId();

        if (matchesForward || matchesReverse) {
            logMessage(logger_level::Info, "Player entered trigger!");

            if (testSoundId != 0 && !audioService->play(testSoundId)) {
                logMessage(logger_level::Warning, "Audio playback was unsuccessful");
            }
        }
    }
}
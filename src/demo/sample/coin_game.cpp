#include "coin_game.h"
#include "entity.h"
#include "scene.h"
#include "logger.h"
#include "keyboard_move.h"
#include "coin_behavior.h"
#include "behavior_component.h"
#include <memory>


void CoinGame::onStart(AudioService& audioService) {
    CoinGame::audioService = &audioService;
    coinSoundId = audioService.loadWav("audio/coin.wav");
}

void CoinGame::playCoinSound() const {
    if (audioService == nullptr){
        logMessage(logger_level::Warning, "Audio service for coin game is not initialized");
        return;
    }
    if (coinSoundId != 0 && !audioService->play(coinSoundId)) {
        logMessage(logger_level::Warning, "Coin sound playback was unsuccessful");
    }
}

void CoinGame::onSceneChanged(Scene& scene, const std::filesystem::path& path) {
    score = 0;
    coinNb = 0;
    marioId = 0;

    for (const auto& entity : scene.getEntities()){
        BehaviorComponent* behaviorComponent = entity->getComponent<BehaviorComponent>();
        if (behaviorComponent != nullptr && behaviorComponent->getBehavior("CoinBehavior")){
            coinNb++;
        }
        if (entity->getName() == "mario" && marioId == 0){
            marioId = entity->getId();
        }
    }
}

void CoinGame::registerBehaviors(BehaviorRegistry& behaviorRegistry) {
    behaviorRegistry.registerBehavior("KeyboardMove", [] {
        return std::make_unique<KeyboardMove>(200.0f);
    });

    behaviorRegistry.registerBehavior("CoinBehavior", [this]() {
        return std::make_unique<CoinBehavior>(this);
    } );
} 

std::uint64_t CoinGame::getMarioId() const {
    return marioId;
}

void CoinGame::onCoinCollected() {
    score++;
    playCoinSound();
    logMessage(logger_level::Info, "Score : " + std::to_string(score));
    if (score == coinNb) {
        logMessage(logger_level::Info, "Victory! Player collected " + std::to_string(score) + " coins!");
    }
}

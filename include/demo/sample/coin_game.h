#pragma once

#include "game_app.h"
#include "audio_service.h"
#include "behavior_registry.h"
#include <cstdint>


class CoinGame: public GameApp {
    public:
        void onStart(AudioService& audioService) override;
        void onSceneChanged(Scene&, const std::filesystem::path&) override;
        void registerBehaviors(BehaviorRegistry&) override;
        void onCoinCollected();
        std::uint64_t getMarioId() const;
        void playCoinSound() const;

    private:
        AudioService::SoundId coinSoundId = 0;
        AudioService* audioService = nullptr;
        int score = 0;
        int coinNb = 0;
        std::uint64_t marioId = 0;
};
#pragma once

#include "game_app.h"
#include "audio_service.h"
#include "behavior_registry.h"


class Phase3DemoGame: public GameApp {
    public:
        void onStart(AudioService& audioService) override;
        void registerBehaviors(BehaviorRegistry&) override;
        void onCollisionEvents(const std::vector<CollisionEvent>&, Scene&) override;

    private:
        AudioService::SoundId testSoundId = 0;
        AudioService* audioService = nullptr;
};
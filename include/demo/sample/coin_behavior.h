#pragma once
#include "behavior.h"

class CoinGame;

class CoinBehavior : public Behavior {
    public:
        CoinBehavior(CoinGame* coinGame);
        void onCollision(const CollisionEvent& event) override;
    
    private:
        bool isCollected = false;
        CoinGame* coinGame = nullptr;
};
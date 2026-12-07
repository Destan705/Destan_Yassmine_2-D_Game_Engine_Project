#include "coin_behavior.h"
#include "collision_events.h"
#include "coin_game.h"
#include "entity.h"
#include "logger.h"

CoinBehavior::CoinBehavior(CoinGame* coinGame) : coinGame(coinGame) {}


void CoinBehavior::onCollision(const CollisionEvent& event) {

    if (coinGame == nullptr || getOwner() == nullptr){
        return;
    }

    bool matchForward = event.entityAId == coinGame->getMarioId() && event.entityBId == getOwner()->getId();
    bool matchBackward = event.entityBId == coinGame->getMarioId() && event.entityAId == getOwner()->getId();

    if ((event.phase == CollisionPhase::Enter) && !isCollected && (coinGame->getMarioId() != 0) && (matchBackward || matchForward)) {
        logMessage(logger_level::Info, "Mario collects coin");
        isCollected = true;
        getOwner()->requestRemoval();
        coinGame->onCoinCollected();
    }
}
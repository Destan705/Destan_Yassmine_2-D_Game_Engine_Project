#include "game_app.h"
#include "gameplay_api.h"

#ifdef _WIN32
#define GAME_EXPORT __declspec(dllexport)
#else
#define GAME_EXPORT __attribute__((visibility("default")))
#endif

#ifndef OMIT_VERSION
extern "C" GAME_EXPORT int getGameplayApiVersion() {
#ifdef BAD_VERSION
    return GAMEPLAY_API_VERSION + 1;
#else
    return GAMEPLAY_API_VERSION;
#endif
}
#endif

#ifndef OMIT_CREATE
extern "C" GAME_EXPORT GameApp* createGame() {
#ifdef NULL_GAME
    return nullptr;
#else
    return new GameApp();
#endif
}
#endif

#ifndef OMIT_DESTROY
extern "C" GAME_EXPORT void destroyGame(GameApp* game) {
    delete game;
}
#endif

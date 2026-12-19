#include "engine.h"
#include "game_app.h"
#include "project_creator.h"
#include "platform.h"
#include "temporary_project.h"
#include <SDL3/SDL.h>
#include <gtest/gtest.h>

namespace {
class SceneTrackingGame : public GameApp {
public:
    std::filesystem::path openedScene;
    void onSceneChanged(Scene&, const std::filesystem::path& path) override {
        openedScene = path;
        SDL_Event event{};
        event.type = SDL_EVENT_QUIT;
        if (!SDL_PushEvent(&event)) {
            throw std::runtime_error(SDL_GetError());
        }
    }
};
class EngineSessionTest : public ::testing::Test {
protected:
    void SetUp() override {
        shutdownPlatform();
        ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE));
        ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy", SDL_HINT_OVERRIDE));
    }
    void TearDown() override {
        shutdownPlatform();
        SDL_ResetHint(SDL_HINT_RENDER_DRIVER);
        SDL_ResetHint(SDL_HINT_AUDIO_DRIVER);
    }
};
}

TEST_F(EngineSessionTest, StartsAgainAndPreservesStartupConfig) {
    TemporaryProject temp;
    const auto project = temp.root / "game";
    createProject(project);
    writeTestFile(project / "assets/scenes/second.json", R"({"version":2,"name":"Second","entities":[]})");
    const auto original = readTestFile(project / "project.json");
    EngineSession session;
    session.scenePath = "scenes/second.json";
    SceneTrackingGame game;
    ASSERT_TRUE(engine(game, project, &session)) << session.errorMessage;
#ifdef ENGINE_EDITOR
    EXPECT_EQ(game.openedScene.generic_string(), "scenes/second.json");
#else
    // Standalone sessions always use the configured startup scene
    EXPECT_EQ(game.openedScene.generic_string(), "scenes/main.json");
#endif
    EXPECT_FALSE(session.buildRequested);
    EXPECT_EQ(readTestFile(project / "project.json"), original);
    EXPECT_EQ(SDL_WasInit(0), 0u);
    EngineSession fresh;
    ASSERT_TRUE(engine(game, project, &fresh)) << fresh.errorMessage;
    EXPECT_EQ(game.openedScene.generic_string(), "scenes/main.json");
}

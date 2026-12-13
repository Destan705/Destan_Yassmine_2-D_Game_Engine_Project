#include "platform.h"
#include "render_api.h"

#include <SDL3/SDL.h>
#include <gtest/gtest.h>
#include <chrono>
#include <filesystem>
#include <string>

namespace {

class PlatformTest : public ::testing::Test {
  protected:
    void SetUp() override {
        shutdownPlatform();
        ConfigureDrivers();
    }

    std::filesystem::path temporaryAssets;

    void TearDown() override {
        // Runs even when a test assertion fails partway through initialization.
        shutdownPlatform();
        if (!temporaryAssets.empty()) {
            std::error_code error;
            std::filesystem::remove_all(temporaryAssets, error);
        }
        SDL_ResetHint(SDL_HINT_AUDIO_DRIVER);
        SDL_ResetHint(SDL_HINT_RENDER_DRIVER);
        SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
    }

    void ConfigureDrivers() {
        // CI has no speakers; drawing tests do not need a physical GPU either.
        ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_AUDIO_DRIVER, "dummy", SDL_HINT_OVERRIDE));
        ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "software", SDL_HINT_OVERRIDE));
    }
};

TEST_F(PlatformTest, CanRenderFrameThroughPublicRenderingApi) {
    ASSERT_TRUE(initializePlatform()) << SDL_GetError();

    beginFrame();
    drawFilledRect(Color{255, 0, 0, 255}, Bounds{10.0f, 20.0f, 50.0f, 50.0f});
    drawTexture();
    presentFrame();
}

TEST_F(PlatformTest, CanInitializeWithExternalAssetsAndNoTestTexture) {
    const auto defaultRoot = getAssetRootPath();
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    temporaryAssets = std::filesystem::temp_directory_path() /
        ("engine external assets " + std::to_string(stamp));
    std::filesystem::create_directories(temporaryAssets);

    // The platform should work even with an empty assets directory
    ASSERT_FALSE(std::filesystem::exists(temporaryAssets / "test.bmp"));
    ASSERT_TRUE(initializePlatform(temporaryAssets)) << SDL_GetError();
    EXPECT_EQ(getAssetRootPath(), std::filesystem::canonical(temporaryAssets));
    beginFrame();
    drawFilledRect(Color{255, 0, 0, 255}, Bounds{10.0f, 20.0f, 50.0f, 50.0f});
    presentFrame();

    // Closing the project shouldn't leave its asset path behind
    shutdownPlatform();
    EXPECT_EQ(getAssetRootPath(), defaultRoot);
}

TEST_F(PlatformTest, ShutdownIsSafeBeforeInitialization) {
    shutdownPlatform();
    EXPECT_EQ(SDL_WasInit(0), 0u);
}

TEST_F(PlatformTest, ShutdownIsSafeWhenCalledTwice) {
    ASSERT_TRUE(initializePlatform()) << SDL_GetError();
    shutdownPlatform();
    shutdownPlatform();
    EXPECT_EQ(SDL_WasInit(0), 0u);
}

TEST_F(PlatformTest, CanInitializeAgainAfterShutdown) {
    ASSERT_TRUE(initializePlatform()) << SDL_GetError();
    shutdownPlatform();
    EXPECT_EQ(SDL_WasInit(0), 0u);

    ConfigureDrivers();
    ASSERT_TRUE(initializePlatform()) << SDL_GetError();
    shutdownPlatform();
    EXPECT_EQ(SDL_WasInit(0), 0u);
}

TEST_F(PlatformTest, VideoInitializationFailureReturnsFalseAndAllowsShutdown) {
    ASSERT_TRUE(
        SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "missing-test-driver", SDL_HINT_OVERRIDE));
    EXPECT_FALSE(initializePlatform());
    shutdownPlatform();
    EXPECT_EQ(SDL_WasInit(0), 0u);
}

TEST_F(PlatformTest, CreatesResizableSDLRendererWindow) {
    // SDL_Renderer chooses its own graphics backend. There should be no
    // requirement to request an OpenGL window explicitly.
    ASSERT_TRUE(initializePlatform()) << SDL_GetError();

    int windowCount = 0;
    SDL_Window** windows = SDL_GetWindows(&windowCount);
    ASSERT_NE(windows, nullptr);
    ASSERT_GT(windowCount, 0);

    // The platform creates one normal top-level window.
    EXPECT_EQ(windowCount, 1);
    EXPECT_NE((SDL_GetWindowFlags(windows[0]) & SDL_WINDOW_RESIZABLE), 0u);
    SDL_free(windows);
}

TEST_F(PlatformTest, RendererCreationFailureCleansUpWindowAndSubsystems) {
    ASSERT_TRUE(SDL_SetHintWithPriority(SDL_HINT_RENDER_DRIVER, "missing-test-renderer",
                                        SDL_HINT_OVERRIDE));
    EXPECT_FALSE(initializePlatform());
    EXPECT_EQ(SDL_WasInit(0), 0u);
    // Catches a dangling window pointer left behind by the failure path.
    shutdownPlatform();
    EXPECT_EQ(SDL_WasInit(0), 0u);

    // Startup can recover once the failing renderer setting is removed.
    ConfigureDrivers();
    ASSERT_TRUE(initializePlatform()) << SDL_GetError();
}

} // namespace

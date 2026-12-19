#include "game_module.h"
#include "game_app.h"
#include "temporary_project.h"
#include <gtest/gtest.h>

namespace {
void expectModuleError(const std::filesystem::path& path, const std::string& diagnostic) {
    try {
        GameModule module(path);
        FAIL() << "Expected module loading to fail: " << path;
    } catch (const std::exception& e) {
        EXPECT_NE(std::string(e.what()).find(diagnostic), std::string::npos) << e.what();
    }
}
}

TEST(GameModuleTest, LoadsAndUnloadsValidModuleRepeatedly) {
    for (int i = 0; i < 2; ++i) {
        EXPECT_NO_THROW({ GameModule module(PHASE6_MODULE_VALID); (void)module.getGame(); });
    }
}

TEST(GameModuleTest, RejectsMissingLibrary) {
    TemporaryProject temp;
    expectModuleError(temp.root / "missing.dll", "does not exist");
}

TEST(GameModuleTest, RejectsMissingExports) {
    expectModuleError(PHASE6_MODULE_NO_CREATE, "createGame");
    expectModuleError(PHASE6_MODULE_NO_DESTROY, "destroyGame");
    expectModuleError(PHASE6_MODULE_NO_VERSION, "getGameplayApiVersion");
}

TEST(GameModuleTest, RejectsIncompatibleVersionAndNullGame) {
    expectModuleError(PHASE6_MODULE_BAD_VERSION, "Incompatible gameplay API version");
    expectModuleError(PHASE6_MODULE_NULL_GAME, "null GameApp");
}

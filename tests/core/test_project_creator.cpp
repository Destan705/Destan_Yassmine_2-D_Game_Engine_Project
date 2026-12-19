#include "project_creator.h"
#include "project_config.h"
#include "process.h"
#include "temporary_project.h"
#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

TEST(ProjectCreatorTest, CreatesIndependentProjectWithAllStarterFiles) {
    TemporaryProject temp;
    const auto root = temp.root / "My Game";
    createProject(root);
    for (const auto* path : {"project.json", "CMakeLists.txt", "README.md", ".gitignore",
                            "src/game.cpp", "src/behaviors/example_behavior.h",
                            "src/behaviors/example_behavior.cpp", "assets/scenes/main.json"}) {
        EXPECT_TRUE(fs::is_regular_file(root / path)) << path;
    }
    EXPECT_TRUE(fs::is_directory(root / "assets/textures"));
    EXPECT_TRUE(fs::is_directory(root / "assets/audio"));
    const auto config = loadProjectConfig(root / "assets", root / "project.json");
    EXPECT_EQ(config.version, 1);
    EXPECT_EQ(config.startupScene.generic_string(), "scenes/main.json");
    EXPECT_FALSE(config.gameplayLibrary.has_value());
    const auto scene = nlohmann::json::parse(readTestFile(root / "assets/scenes/main.json"));
    EXPECT_EQ(scene.at("version"), 2);
    EXPECT_TRUE(scene.at("entities").is_array());
    EXPECT_TRUE(scene.at("entities").empty());
}

TEST(ProjectCreatorTest, RejectsExistingDestinationWithoutChangingFiles) {
    TemporaryProject temp;
    const auto root = temp.root / "existing";
    fs::create_directory(root);
    writeTestFile(root / "keep.txt", "keep me");
    EXPECT_THROW(createProject(root), std::runtime_error);
    EXPECT_EQ(readTestFile(root / "keep.txt"), "keep me");
    EXPECT_FALSE(fs::exists(root / "project.json"));
}

TEST(ProjectCreatorTest, RejectsMissingParentAndEmptyDestination) {
    TemporaryProject temp;
    EXPECT_THROW(createProject(temp.root / "missing" / "game"), std::runtime_error);
    EXPECT_FALSE(fs::exists(temp.root / "missing"));
    EXPECT_THROW(createProject({}), std::invalid_argument);
}

TEST(ProjectCreatorTest, ProjectsReceiveIndependentCopies) {
    TemporaryProject temp;
    createProject(temp.root / "one");
    createProject(temp.root / "two");
    const auto original = readTestFile(temp.root / "two/src/game.cpp");
    writeTestFile(temp.root / "one/src/game.cpp", "changed");
    EXPECT_EQ(readTestFile(temp.root / "two/src/game.cpp"), original);
}

TEST(ProjectCreatorTest, MissingPackagedTemplateDoesNotCreateProject) {
    TemporaryProject temp;
    const auto destination = temp.root / "missing templates";
    // The process fixture lives in a separate directory without starter templates
    const auto result = runProcess({PHASE6_PROCESS_FIXTURE, "create", destination.string()});
    EXPECT_EQ(result.exitCode, 8);
    EXPECT_NE(result.output.find("Project template is missing"), std::string::npos);
    EXPECT_FALSE(fs::exists(destination));
}

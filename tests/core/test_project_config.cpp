#include "project_config.h"
#include "scene_path.h"
#include <gtest/gtest.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace {

class ProjectConfigTest : public ::testing::Test {
protected:
    std::filesystem::path projectRoot;
    std::filesystem::path assetRoot;

    void SetUp() override {
        // Give each test its own project so we never modify our sample assets
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        projectRoot = std::filesystem::temp_directory_path() /
            ("engine project " + std::to_string(stamp));
        assetRoot = projectRoot / "assets";
        std::filesystem::create_directories(assetRoot / "scenes");
        writeFile(assetRoot / "scenes" / "start.json",
                  R"({"version":2,"name":"Test Scene","entities":[]})");
        writeFile(projectRoot / "project.json",
                  R"({"version":1,"startupScene":"scenes/start.json"})");
    }

    void TearDown() override {
        // Clean up even when a test fails
        std::error_code error;
        if (!projectRoot.empty()) {
            std::filesystem::remove_all(projectRoot, error);
        }
    }

    void writeFile(const std::filesystem::path& path, const std::string& contents) {
        std::ofstream file(path);
        file << contents;
        if (!file) {
            throw std::runtime_error("Could not create test file: " + path.string());
        }
    }

    ProjectConfig loadExternalProject() {
        return loadProjectConfig(assetRoot, projectRoot / "project.json");
    }
};

TEST_F(ProjectConfigTest, LoadsExternalProjectWithSpacesInPath) {
    const auto config = loadExternalProject();
    EXPECT_EQ(config.version, 1);
    EXPECT_EQ(config.startupScene.generic_string(), "scenes/start.json");
    EXPECT_EQ(resolveScenePath(assetRoot, config.startupScene.generic_string()),
              std::filesystem::canonical(assetRoot / "scenes/start.json"));
}

TEST_F(ProjectConfigTest, SupportsOldConfigurationLocation) {
    std::filesystem::copy_file(projectRoot / "project.json", assetRoot / "project.json");
    EXPECT_EQ(loadProjectConfig(assetRoot).startupScene.generic_string(), "scenes/start.json");
}

TEST_F(ProjectConfigTest, RejectsMissingAssetsDirectory) {
    std::filesystem::remove_all(assetRoot);
    EXPECT_THROW(loadExternalProject(), std::runtime_error);
}

TEST_F(ProjectConfigTest, RejectsMissingConfiguration) {
    std::filesystem::remove(projectRoot / "project.json");
    EXPECT_THROW(loadExternalProject(), std::runtime_error);
}

TEST_F(ProjectConfigTest, RejectsMissingStartupScene) {
    std::filesystem::remove(assetRoot / "scenes/start.json");
    EXPECT_THROW(loadExternalProject(), std::runtime_error);
}

TEST_F(ProjectConfigTest, RejectsInvalidJson) {
    writeFile(projectRoot / "project.json", "not json");
    EXPECT_THROW(loadExternalProject(), std::runtime_error);
}

TEST_F(ProjectConfigTest, RejectsUnsupportedVersion) {
    writeFile(projectRoot / "project.json",
              R"({"version":99,"startupScene":"scenes/start.json"})");
    EXPECT_THROW(loadExternalProject(), std::runtime_error);
}

TEST_F(ProjectConfigTest, RejectsStartupSceneOutsideScenesDirectory) {
    writeFile(projectRoot / "project.json",
              R"({"version":1,"startupScene":"../start.json"})");
    EXPECT_THROW(loadExternalProject(), std::invalid_argument);
}

TEST_F(ProjectConfigTest, GameplayLibraryIsOptional) {
    EXPECT_FALSE(loadExternalProject().gameplayLibrary.has_value());
}

TEST_F(ProjectConfigTest, GameplayPathIsRelativeToProjectRoot) {
    writeFile(projectRoot / "gameplay.dll", "placeholder for path validation");
    writeFile(projectRoot / "project.json",
              R"({"version":1,"startupScene":"scenes/start.json","gameplayLibrary":"gameplay.dll"})");
    const auto config = loadExternalProject();
    ASSERT_TRUE(config.gameplayLibrary.has_value());
    EXPECT_EQ(*config.gameplayLibrary, std::filesystem::canonical(projectRoot / "gameplay.dll"));
}

TEST_F(ProjectConfigTest, MissingGameplayLibraryIsAllowedOnlyForBuild) {
    writeFile(projectRoot / "project.json",
              R"({"version":1,"startupScene":"scenes/start.json","gameplayLibrary":"missing.dll"})");
    EXPECT_THROW(loadExternalProject(), std::runtime_error);
    const auto config = loadProjectConfig(assetRoot, projectRoot / "project.json", false);
    ASSERT_TRUE(config.gameplayLibrary.has_value());
    EXPECT_EQ(*config.gameplayLibrary, std::filesystem::canonical(projectRoot) / "missing.dll");
}

TEST_F(ProjectConfigTest, RejectsInvalidGameplayPathsEvenWhenBuilding) {
    for (const auto* value : {"\"\"", "42", "\"../outside.dll\"", "\"/outside.dll\"",
                              "\"C:/outside.dll\"", "\"assets/../gameplay.dll\""}) {
        writeFile(projectRoot / "project.json",
                  std::string(R"({"version":1,"startupScene":"scenes/start.json","gameplayLibrary":)") + value + "}");
        EXPECT_THROW(loadProjectConfig(assetRoot, projectRoot / "project.json", false), std::invalid_argument) << value;
    }
}

TEST_F(ProjectConfigTest, RejectsDirectoryAsGameplayLibrary) {
    writeFile(projectRoot / "project.json",
              R"({"version":1,"startupScene":"scenes/start.json","gameplayLibrary":"assets"})");
    EXPECT_THROW(loadProjectConfig(assetRoot, projectRoot / "project.json", false), std::runtime_error);
}

TEST_F(ProjectConfigTest, RejectsGameplaySymlinkEscapingProject) {
    std::error_code error;
    const auto outside = projectRoot.parent_path() / (projectRoot.filename().string() + " outside.dll");
    writeFile(outside, "not a real module");
    std::filesystem::create_symlink(outside, projectRoot / "link.dll", error);
    if (error) {
        std::filesystem::remove(outside);
        GTEST_SKIP() << error.message();
    }
    writeFile(projectRoot / "project.json",
              R"({"version":1,"startupScene":"scenes/start.json","gameplayLibrary":"link.dll"})");
    EXPECT_THROW(loadExternalProject(), std::invalid_argument);
    std::filesystem::remove(outside);
}

} // namespace

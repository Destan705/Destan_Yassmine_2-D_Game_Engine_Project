#include "project_preferences.h"
#include "temporary_project.h"
#include <gtest/gtest.h>

TEST(ProjectPreferencesTest, MissingFileStartsWithEmptyHistory) {
    TemporaryProject temp;
    const auto prefs = loadPreferences(temp.root / "preferences.json");
    EXPECT_TRUE(prefs.recentProjects.empty());
    EXPECT_TRUE(prefs.lastCreateDirectory.empty());
    EXPECT_TRUE(prefs.lastOpenDirectory.empty());
}

TEST(ProjectPreferencesTest, SavesAndLoadsRecentProjectsAndDirectories) {
    TemporaryProject temp;
    const auto path = temp.root / "preferences.json";
    ProjectPreferences prefs;
    prefs.lastCreateDirectory = temp.root / "create folder";
    prefs.lastOpenDirectory = temp.root / "open folder";
    addRecentProject(prefs, temp.root / "first");
    addRecentProject(prefs, temp.root / "second");
    savePreferences(prefs, path);
    const auto loaded = loadPreferences(path);
    EXPECT_EQ(loaded.recentProjects, prefs.recentProjects);
    EXPECT_EQ(loaded.lastCreateDirectory, prefs.lastCreateDirectory);
    EXPECT_EQ(loaded.lastOpenDirectory, prefs.lastOpenDirectory);
    removeRecentProject(prefs, temp.root / "first");
    savePreferences(prefs, path);
    EXPECT_EQ(loadPreferences(path).recentProjects, prefs.recentProjects);
    EXPECT_FALSE(std::filesystem::exists(temp.root / "preferences.json.tmp"));
}

TEST(ProjectPreferencesTest, LimitsHistoryAndMovesDuplicatesToFront) {
    TemporaryProject temp;
    ProjectPreferences prefs;
    for (int i = 0; i < 7; ++i) {
        addRecentProject(prefs, temp.root / std::to_string(i));
    }
    ASSERT_EQ(prefs.recentProjects.size(), 5u);
    EXPECT_EQ(prefs.recentProjects.front(), temp.root / "6");
    EXPECT_EQ(prefs.recentProjects.back(), temp.root / "2");
    addRecentProject(prefs, temp.root / "3");
    ASSERT_EQ(prefs.recentProjects.size(), 5u);
    EXPECT_EQ(prefs.recentProjects.front(), temp.root / "3");
    removeRecentProject(prefs, temp.root / "3");
    EXPECT_EQ(prefs.recentProjects.size(), 4u);
}

TEST(ProjectPreferencesTest, RejectsMalformedJsonAndRelativePaths) {
    TemporaryProject temp;
    const auto path = temp.root / "preferences.json";
    writeTestFile(path, "not json");
    EXPECT_THROW(loadPreferences(path), std::exception);
    writeTestFile(path, R"({"recentProjects":["relative/game"]})");
    EXPECT_THROW(loadPreferences(path), std::runtime_error);
}

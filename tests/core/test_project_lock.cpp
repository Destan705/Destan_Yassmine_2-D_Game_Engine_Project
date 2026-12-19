#include "project_lock.h"
#include "temporary_project.h"
#include <gtest/gtest.h>

TEST(ProjectLockTest, RejectsSecondLockAndAllowsReopeningAfterRelease) {
    TemporaryProject temp;
    {
        ProjectLock lock(temp.root);
        EXPECT_EQ(lock.getBuildRoot(), temp.root / ".game-build");
        EXPECT_THROW(ProjectLock second(temp.root), std::runtime_error);
    }
    EXPECT_TRUE(std::filesystem::is_regular_file(temp.root / ".game-build/session.lock"));
    EXPECT_NO_THROW(ProjectLock reopened(temp.root));
}

TEST(ProjectLockTest, IndependentProjectsCanBeLockedTogether) {
    TemporaryProject first;
    TemporaryProject second;
    ProjectLock lock(first.root);
    EXPECT_NO_THROW(ProjectLock other(second.root));
}

TEST(ProjectLockTest, RejectsRedirectedBuildDirectory) {
    TemporaryProject temp;
    TemporaryProject outside;
    std::error_code error;
    std::filesystem::create_directory_symlink(outside.root, temp.root / ".game-build", error);
    if (error) GTEST_SKIP() << "Directory symlinks not available: " << error.message();
    EXPECT_THROW(ProjectLock lock(temp.root), std::runtime_error);
    EXPECT_FALSE(std::filesystem::exists(outside.root / "session.lock"));
}

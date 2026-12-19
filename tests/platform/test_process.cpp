#include "process.h"
#include "project_lock.h"
#include "temporary_project.h"
#include <gtest/gtest.h>

TEST(ProcessTest, PreservesArgumentsAndCapturesBothStreamsAndExitCode) {
    const auto result = runProcess({PHASE6_PROCESS_FIXTURE, "a path with spaces", "literal & value"});
    EXPECT_EQ(result.exitCode, 23);
    EXPECT_NE(result.output.find("argument 1: a path with spaces"), std::string::npos);
    EXPECT_NE(result.output.find("argument 2: literal & value"), std::string::npos);
    EXPECT_NE(result.output.find("fixture stderr"), std::string::npos);
}

TEST(ProcessTest, RejectsEmptyCommand) {
    EXPECT_THROW(runProcess({}), std::invalid_argument);
    EXPECT_THROW(runProcess({""}), std::invalid_argument);
}

TEST(ProcessTest, ReportsMissingExecutable) {
    TemporaryProject temp;
    // Some platforms fail to launch; others report failure from the child
    try {
        const auto result = runProcess({(temp.root / "missing_executable").string()});
        EXPECT_NE(result.exitCode, 0);
    } catch (const std::runtime_error& error) {
        EXPECT_FALSE(std::string(error.what()).empty());
    }
}

TEST(ProcessTest, ProjectLockIsExclusiveAcrossProcesses) {
    TemporaryProject temp;
    {
        ProjectLock lock(temp.root);
        const auto result = runProcess({PHASE6_PROCESS_FIXTURE, "lock", temp.root.string()});
        EXPECT_EQ(result.exitCode, 7);
        EXPECT_NE(result.output.find("already open or building"), std::string::npos);
    }
    EXPECT_EQ(runProcess({PHASE6_PROCESS_FIXTURE, "lock", temp.root.string()}).exitCode, 0);
}

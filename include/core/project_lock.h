#pragma once

#include <filesystem>
#include <memory>

// Keep a project session and its gameplay builds from running at the same time
class ProjectLock {
public:
    explicit ProjectLock(const std::filesystem::path& projectRoot);
    ~ProjectLock();

    ProjectLock(const ProjectLock&) = delete;
    ProjectLock& operator=(const ProjectLock&) = delete;

    const std::filesystem::path& getBuildRoot() const;

private:
    struct LockHandle;
    std::filesystem::path buildRoot;
    std::unique_ptr<LockHandle> handle;
};

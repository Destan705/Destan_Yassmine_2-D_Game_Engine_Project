#include "project_lock.h"

#include <stdexcept>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

struct ProjectLock::LockHandle {
#ifdef _WIN32
    HANDLE file = INVALID_HANDLE_VALUE;
    ~LockHandle() {
        if (file != INVALID_HANDLE_VALUE) {
            CloseHandle(file);
        }
    }
#else
    int file = -1;
    ~LockHandle() {
        if (file >= 0) {
            close(file);
        }
    }
#endif
};

ProjectLock::ProjectLock(const fs::path& projectRoot) {
    buildRoot = fs::canonical(projectRoot) / ".game-build";
    fs::create_directories(buildRoot);
    if (fs::is_symlink(fs::symlink_status(buildRoot)) || fs::canonical(buildRoot) != buildRoot) {
        throw std::runtime_error("The .game-build directory must not redirect to another location");
    }

    // Leave the lock file in place; the operating system releases the lock when we exit
    const auto lockPath = buildRoot / "session.lock";
    handle = std::make_unique<LockHandle>();
#ifdef _WIN32
    handle->file = CreateFileW(lockPath.c_str(), GENERIC_READ | GENERIC_WRITE, 0,
                              nullptr, OPEN_ALWAYS, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle->file == INVALID_HANDLE_VALUE) {
        const auto error = GetLastError();
        if (error == ERROR_SHARING_VIOLATION || error == ERROR_LOCK_VIOLATION) {
            throw std::runtime_error("Project is already open or building; close the other session first");
        }
        throw std::system_error(static_cast<int>(error), std::system_category(), "Could not lock project");
    }
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(handle->file, &info) ||
        (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))) {
        throw std::runtime_error("Project lock must be a regular file");
    }
#else
    handle->file = open(lockPath.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK, 0600);
    if (handle->file < 0) {
        throw std::system_error(errno, std::generic_category(), "Could not open project lock");
    }
    struct stat info{};
    if (fstat(handle->file, &info) != 0 || !S_ISREG(info.st_mode)) {
        throw std::runtime_error("Project lock must be a regular file");
    }
    if (flock(handle->file, LOCK_EX | LOCK_NB) != 0) {
        const auto error = errno;
        if (error == EWOULDBLOCK || error == EAGAIN) {
            throw std::runtime_error("Project is already open or building; close the other session first");
        }
        throw std::system_error(error, std::generic_category(), "Could not lock project");
    }
#endif
}

ProjectLock::~ProjectLock() = default;

const fs::path& ProjectLock::getBuildRoot() const {
    return buildRoot;
}

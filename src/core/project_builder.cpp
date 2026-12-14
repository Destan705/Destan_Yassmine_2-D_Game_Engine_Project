#include "project_builder.h"
#include "project_config.h"
#include "project_lock.h"
#include "game_module.h"
#include "process.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <charconv>
#include <fstream>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

std::string pathText(const fs::path& path) {
    const auto text = path.generic_u8string();
    return std::string(text.begin(), text.end());
}

fs::path utf8Path(const std::string& text) {
    return fs::path(std::u8string(text.begin(), text.end()));
}

std::string readFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Could not read file: " + pathText(path));
    }
    std::string contents((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (file.bad()) {
        throw std::runtime_error("Could not finish reading file: " + pathText(path));
    }
    return contents;
}

// Keep ownership markers separate from CMake's generated files
const std::string workspaceMarker = "engine-game-workspace-v1\n";
const char* releaseMarker = ".engine-release";

void writeFile(const fs::path& path, const std::string& contents) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file << contents;
    file.close();
    if (!file) {
        throw std::runtime_error("Could not write file: " + pathText(path));
    }
}

bool isRealDirectory(const fs::path& path) {
    return fs::is_directory(fs::symlink_status(path)) && fs::canonical(path) == path;
}

bool isRealFile(const fs::path& path) {
    return fs::is_regular_file(fs::symlink_status(path)) && fs::canonical(path) == path;
}

fs::path prepareWorkspace(const fs::path& buildRoot, const std::string& identity) {
    const auto workspace = buildRoot / "workspace";
    const auto marker = workspace / ".engine-workspace";
    if (fs::exists(fs::symlink_status(workspace))) {
        if (!isRealDirectory(workspace) || !isRealFile(marker)) {
            throw std::runtime_error("Unrecognized build workspace; move it out of .game-build before retrying");
        }
        const auto previous = readFile(marker);
        if (!previous.starts_with(workspaceMarker)) {
            throw std::runtime_error("Unrecognized build workspace marker");
        }
        if (previous == identity) {
            return workspace;
        }
        // CMake caches absolute paths and toolchain information
        fs::remove_all(workspace);
    }
    if (!fs::create_directory(workspace)) {
        throw std::runtime_error("Could not create gameplay build workspace");
    }
    writeFile(marker, identity);
    return workspace;
}

unsigned int releaseNumber(const fs::path& path) {
    const auto name = pathText(path.filename());
    if (!name.starts_with("release-")) {
        return 0;
    }
    unsigned int number = 0;
    const auto parsed = std::from_chars(name.data() + 8, name.data() + name.size(), number);
    if (parsed.ec != std::errc{} || parsed.ptr != name.data() + name.size() ||
        name != "release-" + std::to_string(number)) {
        return 0;
    }
    return number;
}

fs::path createReleaseDirectory(const fs::path& releases) {
    unsigned int largest = 0;
    for (const auto& entry : fs::directory_iterator(releases)) {
        largest = std::max(largest, releaseNumber(entry.path()));
    }
    if (largest == std::numeric_limits<unsigned int>::max()) {
        throw std::runtime_error("Could not allocate a new gameplay release");
    }
    const auto directory = releases / ("release-" + std::to_string(largest + 1));
    if (!fs::create_directory(directory)) {
        throw std::runtime_error("Could not create gameplay release directory");
    }
    return directory;
}

// The generated manifest contains only the module filename, never a path
fs::path findLibrary(const fs::path& buildDirectory) {
    auto name = readFile(buildDirectory / "gameplay-library.txt");
    if (!name.empty() && name.back() == '\n') {
        name.pop_back();
    }
    if (!name.empty() && name.back() == '\r') {
        name.pop_back();
    }
    if (name.empty() || name == "." || name == ".." || name == releaseMarker ||
        name == "project.json.tmp" || name.find_first_of("/\\:\r\n") != std::string::npos || name.find('\0') != std::string::npos) {
        throw std::runtime_error("Invalid gameplay-library.txt: expected a single library filename");
    }
    const auto library = buildDirectory / utf8Path(name);
    if (!fs::is_regular_file(library) || fs::canonical(library) != library) {
        throw std::runtime_error("Expected gameplay library was not generated: " + pathText(library));
    }
    return library;
}

// A release is ours only if it has the expected marker and contains no unrelated files
bool isManagedRelease(const fs::path& directory) {
    const auto marker = directory / releaseMarker;
    if (!releaseNumber(directory) || !isRealDirectory(directory) || !isRealFile(marker)) {
        return false;
    }
    const auto name = readFile(marker);
    if (name.empty() || name == "." || name == ".." || name == releaseMarker ||
        name.find_first_of("/\\:\r\n") != std::string::npos || name.find('\0') != std::string::npos) {
        return false;
    }
    const auto library = directory / utf8Path(name);
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (entry.path() != marker && (entry.path() != library || !isRealFile(library))) {
            return false;
        }
    }
    return true;
}

// Prefer the previously active release as the backup, otherwise keep the newest managed release
void pruneReleases(const fs::path& releases, const fs::path& active,
                   const std::optional<fs::path>& previousLibrary, BuildResult& result) {
    std::vector<fs::path> candidates;
    for (const auto& entry : fs::directory_iterator(releases)) {
        if (entry.path() != active && isManagedRelease(entry.path())) {
            candidates.push_back(entry.path());
        }
    }
    std::sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
        return releaseNumber(a) > releaseNumber(b);
    });
    fs::path backup;
    for (const auto& directory : candidates) {
        if (previousLibrary && previousLibrary->parent_path() == directory && isRealFile(*previousLibrary)) {
            backup = directory;
            break;
        }
    }
    if (backup.empty()) {
        for (const auto& directory : candidates) {
            if (isRealFile(directory / utf8Path(readFile(directory / releaseMarker)))) {
                backup = directory;
                break;
            }
        }
    }
    for (const auto& directory : candidates) {
        if (directory == backup) {
            continue;
        }
        // Never recursively delete a release: leave unexpected user files untouched
        const auto marker = directory / releaseMarker;
        const auto library = directory / utf8Path(readFile(marker));
        std::error_code error;
        fs::remove(library, error);
        if (!error) {
            fs::remove(marker, error);
        }
        if (!error) {
            fs::remove(directory, error);
        }
        if (error) {
            result.output += "Warning: Could not clean old gameplay release: " + pathText(directory) +
                             ": " + error.message() + "\n";
        } else {
            result.output += "Removed old gameplay release: " + pathText(directory) + "\n";
        }
    }
}

void runBuildStep(const std::vector<std::string>& args, const std::string& step, BuildResult& result) {
    result.output += step + "\n";
    const auto process = runProcess(args);
    result.output += process.output;
    if (result.output.back() != '\n') {
        result.output += '\n';
    }
    if (process.exitCode != 0) {
        throw std::runtime_error(step + " failed (exit code " + std::to_string(process.exitCode) + ")");
    }
}

// Preserve all other project settings and replace the file only after writing succeeds
void publishLibrary(const fs::path& configPath, const fs::path& buildDirectory,
                    const fs::path& relativeLibrary, const std::string& originalConfig) {
    auto config = json::parse(originalConfig);
    config["gameplayLibrary"] = pathText(relativeLibrary);
    const auto temporary = buildDirectory / "project.json.tmp";
    std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
    if (!file) {
        throw std::runtime_error("Could not write temporary project configuration");
    }
    file << config.dump(4) << '\n';
    file.close();
    if (!file) {
        throw std::runtime_error("Could not finish writing temporary project configuration");
    }
    if (readFile(configPath) != originalConfig) {
        throw std::runtime_error("Project configuration changed during the build; please retry");
    }
    // Do not remove the original first: if renaming fails, it must stay intact
    fs::rename(temporary, configPath);
}

}

BuildResult buildProject(const fs::path& projectRoot) {
    BuildResult result;
    std::unique_ptr<ProjectLock> lock;
    fs::path releaseDirectory;
    try {
        if (projectRoot.empty() || !fs::is_directory(projectRoot)) {
            throw std::runtime_error("Project directory does not exist: " + pathText(projectRoot));
        }
        const auto root = fs::canonical(projectRoot);
        const auto configPath = root / "project.json";
        if (!fs::is_regular_file(root / "CMakeLists.txt")) {
            throw std::runtime_error("Project has no CMakeLists.txt; create or migrate a gameplay project first");
        }
        // A deleted old DLL must not prevent compiling a replacement
        lock = std::make_unique<ProjectLock>(root);
        const auto previousConfig = loadProjectConfig(root / "assets", configPath, false);
        const auto originalConfig = readFile(configPath);

        const char* base = SDL_GetBasePath();
        if (!base) {
            throw std::runtime_error("Could not locate engine build settings: " + std::string(SDL_GetError()));
        }
        const auto basePath = utf8Path(base);
        const auto settingsText = readFile(basePath / "build_settings.json");
        const auto settings = json::parse(settingsText);
        if (settings.at("multiConfig") == "true") {
            throw std::runtime_error("Automatic gameplay builds require a single-configuration engine build for now");
        }
        const auto cmake = settings.at("cmake").get<std::string>();
        const auto compiler = settings.at("compiler").get<std::string>();
        const auto makeProgram = settings.at("makeProgram").get<std::string>();
        const auto sdk = (basePath / utf8Path(settings.at("sdk").get<std::string>())).lexically_normal();
        if (!fs::is_regular_file(utf8Path(cmake))) {
            throw std::runtime_error("CMake executable is missing: " + cmake);
        }
        if (!fs::is_regular_file(utf8Path(compiler))) {
            throw std::runtime_error("C++ compiler is missing: " + compiler);
        }
        if (!makeProgram.empty() && !fs::is_regular_file(utf8Path(makeProgram))) {
            throw std::runtime_error("Build tool is missing: " + makeProgram);
        }
        if (!fs::is_regular_file(sdk / "EngineSDKConfig.cmake")) {
            throw std::runtime_error("Engine SDK is missing: " + pathText(sdk));
        }

        const auto& buildRoot = lock->getBuildRoot();
        const auto releases = buildRoot / "releases";
        fs::create_directories(releases);
        if (!isRealDirectory(releases)) {
            throw std::runtime_error("The gameplay releases directory must not redirect to another location");
        }
        // Do not compile over a library that someone manually configured from the workspace
        if (previousConfig.gameplayLibrary) {
            const auto relative = previousConfig.gameplayLibrary->lexically_relative(buildRoot / "workspace");
            if (!relative.empty() && *relative.begin() != "..") {
                throw std::runtime_error("Project references the build workspace; move the library outside it before building");
            }
        }
        const auto buildDirectory = prepareWorkspace(buildRoot,
            workspaceMarker + pathText(root) + "\n" + pathText(sdk) + "\n" + settingsText);
        std::vector<std::string> configure = {
            cmake, "-S", pathText(root), "-B", pathText(buildDirectory),
            "-G", settings.at("generator").get<std::string>(),
            "-DCMAKE_CXX_COMPILER=" + compiler,
            "-DCMAKE_BUILD_TYPE=" + settings.at("buildType").get<std::string>(),
            "-DEngineSDK_DIR=" + pathText(sdk)
        };
        if (!makeProgram.empty()) {
            configure.push_back("-DCMAKE_MAKE_PROGRAM=" + makeProgram);
        }
        for (const auto& [key, variable] : std::vector<std::pair<std::string, std::string>>{
                 {"osxArchitectures", "CMAKE_OSX_ARCHITECTURES"},
                 {"osxSysroot", "CMAKE_OSX_SYSROOT"},
                 {"osxDeploymentTarget", "CMAKE_OSX_DEPLOYMENT_TARGET"}}) {
            const auto value = settings.at(key).get<std::string>();
            if (!value.empty()) {
                configure.push_back("-D" + variable + "=" + value);
            }
        }
        runBuildStep(configure, "Configuring gameplay", result);
        runBuildStep({cmake, "--build", pathText(buildDirectory), "--target", "gameplay"},
                     "Compiling gameplay", result);

        const auto compiledLibrary = findLibrary(buildDirectory);
        // Publish a separate copy so future incremental builds cannot overwrite it
        releaseDirectory = createReleaseDirectory(releases);
        const auto library = releaseDirectory / compiledLibrary.filename();
        fs::copy_file(compiledLibrary, library);
        result.output += "Validating gameplay library\n";
        {
            GameModule module(library);
        }
        writeFile(releaseDirectory / releaseMarker, pathText(library.filename()));
        // Prepare the result before publishing so no later work can invalidate a successful build
        result.libraryPath = library;
        result.message = "Gameplay build successful; project configuration updated";
        publishLibrary(configPath, releaseDirectory, library.lexically_relative(root), originalConfig);
        result.success = true;
        // Cleanup is best effort: a successful publication must remain successful
        try {
            pruneReleases(releases, releaseDirectory, previousConfig.gameplayLibrary, result);
        } catch (const std::exception& e) {
            result.output += "Warning: Could not clean old gameplay releases: " + std::string(e.what()) + "\n";
        }
    } catch (const std::exception& e) {
        if (!result.success) {
            result.libraryPath.clear();
            result.message = e.what();
        }
    } catch (...) {
        if (!result.success) {
            result.libraryPath.clear();
            result.message = "Unknown gameplay build error";
        }
    }
    // Keep the incremental workspace after failures, but discard any unpublished release
    if (!result.success && !releaseDirectory.empty()) {
        std::error_code error;
        fs::remove_all(releaseDirectory, error);
        if (error) {
            result.output += "Warning: Could not clean unsuccessful gameplay release: " + error.message() + "\n";
        }
    }
    return result;
}

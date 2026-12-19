#pragma once

#include <filesystem>
#include <fstream>
#include <iterator>
#include <random>
#include <stdexcept>
#include <string>

// Each test owns its temporary directory and never modifies repository assets
class TemporaryProject {
public:
    TemporaryProject() {
        std::random_device random;
        for (int attempt = 0; attempt < 100; ++attempt) {
            auto candidate = std::filesystem::temp_directory_path() /
                ("phase6 project " + std::to_string(random()) + "-" + std::to_string(random()));
            if (std::filesystem::create_directory(candidate)) {
                root = std::filesystem::canonical(candidate);
                return;
            }
        }
        throw std::runtime_error("Could not allocate temporary test project");
    }
    ~TemporaryProject() {
        std::error_code error;
        std::filesystem::remove_all(root, error);
    }
    TemporaryProject(const TemporaryProject&) = delete;
    TemporaryProject& operator=(const TemporaryProject&) = delete;

    std::filesystem::path root;
};

inline void writeTestFile(const std::filesystem::path& path, const std::string& contents) {
    std::ofstream file(path, std::ios::binary);
    file << contents;
    file.close();
    if (!file) {
        throw std::runtime_error("Could not write test file: " + path.string());
    }
}

inline std::string readTestFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Could not read test file: " + path.string());
    }
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

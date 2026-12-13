#pragma once

#include <filesystem>
#include <optional>

// An empty path selects the sample game and nullopt means the user exited
std::optional<std::filesystem::path> selectProject();

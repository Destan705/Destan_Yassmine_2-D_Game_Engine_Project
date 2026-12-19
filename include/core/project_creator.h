#pragma once

#include <filesystem>

// Create a new project without overwriting an existing directory
void createProject(const std::filesystem::path& projectRoot);

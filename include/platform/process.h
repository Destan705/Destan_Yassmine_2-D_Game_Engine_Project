#pragma once

#include <string>
#include <vector>

struct ProcessResult {
    int exitCode;
    std::string output;
};

// Run a program directly and collect its standard output and errors
ProcessResult runProcess(const std::vector<std::string>& arguments);

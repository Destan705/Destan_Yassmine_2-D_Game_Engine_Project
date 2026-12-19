#include "project_lock.h"
#include "project_creator.h"
#include <exception>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc == 3 && std::string(argv[1]) == "create") {
        try {
            createProject(argv[2]);
            return 0;
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            return 8;
        }
    }
    if (argc == 3 && std::string(argv[1]) == "lock") {
        try {
            ProjectLock lock(argv[2]);
            std::cout << "Lock acquired\n";
            return 0;
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            return 7;
        }
    }
    for (int i = 1; i < argc; ++i) {
        std::cout << "argument " << i << ": " << argv[i] << '\n';
    }
    std::cerr << "fixture stderr\n";
    return 23;
}

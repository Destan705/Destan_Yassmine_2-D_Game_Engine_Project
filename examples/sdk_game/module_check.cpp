#include "game_module.h"
#include "game_app.h"
#include "behavior_registry.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: module_check <gameplay library>\n";
        return 1;
    }

    try {
        {
            GameModule module{std::filesystem::path(argv[1])};
            std::cout << "Gameplay library loaded and GameApp created\n";

            // Keep the registry and behavior inside the module's lifetime
            BehaviorRegistry registry;
            module.getGame().registerBehaviors(registry);
            if (!registry.has("ExampleMove")) {
                throw std::runtime_error("ExampleMove was not registered");
            }
            auto behavior = registry.create("ExampleMove");
            behavior->start();
            std::cout << "ExampleMove registered and started\n";
            behavior->cleanup();
        }
        std::cout << "GameApp destroyed and gameplay library unloaded\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Module check failed: " << e.what() << '\n';
        return 1;
    } catch (...) {
        std::cerr << "Module check failed: unknown error\n";
        return 1;
    }
}

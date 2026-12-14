#include "process.h"

#include <SDL3/SDL.h>
#include <cstddef>
#include <memory>
#include <stdexcept>

namespace {

struct Properties {
    SDL_PropertiesID id = SDL_CreateProperties();
    ~Properties() {
        if (id) {
            SDL_DestroyProperties(id);
        }
    }
};

}

ProcessResult runProcess(const std::vector<std::string>& arguments) {
    if (arguments.empty() || arguments.front().empty()) {
        throw std::invalid_argument("A process needs an executable");
    }

    // SDL expects a null-terminated array of arguments, not a shell command
    std::vector<const char*> args;
    for (const auto& argument : arguments) {
        args.push_back(argument.c_str());
    }
    args.push_back(nullptr);

    Properties props;
    if (!props.id ||
        !SDL_SetPointerProperty(props.id, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args.data()) ||
        !SDL_SetNumberProperty(props.id, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP) ||
        !SDL_SetBooleanProperty(props.id, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true)) {
        throw std::runtime_error("Could not configure process: " + std::string(SDL_GetError()));
    }

    std::unique_ptr<SDL_Process, decltype(&SDL_DestroyProcess)> process(
        SDL_CreateProcessWithProperties(props.id), SDL_DestroyProcess);
    if (!process) {
        throw std::runtime_error("Could not launch " + arguments.front() + ": " + SDL_GetError());
    }

    // Read before waiting so a compiler with lots of output cannot fill the pipe
    std::size_t size = 0;
    int exitCode = -1;
    std::unique_ptr<void, decltype(&SDL_free)> data(SDL_ReadProcess(process.get(), &size, &exitCode), SDL_free);
    if (!data) {
        const std::string error = SDL_GetError();
        SDL_KillProcess(process.get(), true);
        SDL_WaitProcess(process.get(), true, nullptr);
        throw std::runtime_error("Could not read process output: " + error);
    }

    return {exitCode, std::string(static_cast<const char*>(data.get()), size)};
}

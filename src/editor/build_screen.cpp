#include "build_screen.h"
#include "editor.h"
#include "editor_theme.h"
#include "project_builder.h"
#include "project_config.h"

#include <SDL3/SDL.h>
#include "imgui.h"
#include "imgui_impl_sdl3.h"

#include <chrono>
#include <future>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct VideoSession {
    ~VideoSession() { SDL_Quit(); }
};

std::string pathText(const std::filesystem::path& path) {
    const auto text = path.generic_u8string();
    return std::string(text.begin(), text.end());
}

// A failed first build can still leave a valid project without gameplay
bool canOpenProject(const std::filesystem::path& root, bool& hasLibrary) {
    try {
        const auto config = loadProjectConfig(root / "assets", root / "project.json");
        hasLibrary = config.gameplayLibrary.has_value();
        return true;
    } catch (...) {
        hasLibrary = false;
        return false;
    }
}

}

BuildScreenChoice showBuildScreen(const std::filesystem::path& projectRoot) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        const std::string error = SDL_GetError();
        SDL_Quit();
        throw std::runtime_error("Could not initialize build screen: " + error);
    }
    VideoSession videoSession;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("2D Game Engine - Build Game", 900, 640,
                         SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY), SDL_DestroyWindow);
    if (!window) {
        throw std::runtime_error("Could not create build window: " + std::string(SDL_GetError()));
    }
    SDL_SetWindowMinimumSize(window.get(), 640, 400);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    if (!renderer) {
        throw std::runtime_error("Could not create build renderer: " + std::string(SDL_GetError()));
    }
    const bool vsync = SDL_SetRenderVSync(renderer.get(), 1);
    Editor editor(window.get(), renderer.get(), false);

    // The future is destroyed before the Editor and SDL even if an exception occurs
    std::future<BuildResult> worker;
    BuildResult result;
    std::vector<char> outputBuffer(1, '\0');
    bool building = false;
    bool closeRequested = false;
    bool canOpen = false;
    bool hasLibrary = false;
    std::string clipboardFeedback;
    const auto startBuild = [&] {
        result = BuildResult{};
        outputBuffer.assign(1, '\0');
        clipboardFeedback.clear();
        canOpen = false;
        try {
            worker = std::async(std::launch::async, [projectRoot] {
                return buildProject(projectRoot);
            });
            building = true;
        } catch (const std::exception& e) {
            result.message = std::string("Could not start build worker: ") + e.what();
            building = false;
            canOpen = canOpenProject(projectRoot, hasLibrary);
        }
    };
    startBuild();

    const auto projectText = pathText(projectRoot);
    BuildScreenChoice choice = BuildScreenChoice::BackToProjects;
    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
                 event.window.windowID == SDL_GetWindowID(window.get()))) {
                closeRequested = true;
            }
        }

        // Poll without blocking so rendering and input stay on the main thread
        if (building && worker.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
            try {
                result = worker.get();
            } catch (const std::exception& e) {
                result.message = e.what();
            } catch (...) {
                result.message = "Unknown build worker error";
            }
            building = false;
            canOpen = canOpenProject(projectRoot, hasLibrary);
            outputBuffer.assign(result.output.begin(), result.output.end());
            outputBuffer.push_back('\0');
        }
        // Do not quit SDL or detach the worker while a build is running
        if (closeRequested && !building) {
            break;
        }

        editor.beginFrame();
        const auto* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        const auto flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                           ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                           ImGuiWindowFlags_NoSavedSettings;
        if (ImGui::Begin("##BuildScreen", nullptr, flags)) {
            EditorTheme::heading("Build Game", 23.0f);
            ImGui::TextWrapped("Project: %s", projectText.c_str());
            ImGui::Separator();
            if (building) {
                ImGui::TextUnformatted("Building gameplay...");
                ImGui::ProgressBar(-static_cast<float>(ImGui::GetTime()), ImVec2(-1, 0), "");
                ImGui::TextWrapped("Compiler output will appear when the build finishes.");
                if (closeRequested) {
                    ImGui::TextWrapped("Returning to projects when the current build finishes.");
                }
            } else {
                const auto color = result.success ? ImVec4(0.45f, 0.85f, 0.55f, 1.0f)
                                                  : ImVec4(1.0f, 0.45f, 0.45f, 1.0f);
                ImGui::TextColored(color, "%s", result.success ? "Build successful" : "Build failed");
                ImGui::TextWrapped("%s", result.message.c_str());
                if (!canOpen) {
                    ImGui::TextWrapped("The project cannot currently be opened. Fix the build or configuration and retry.");
                }
                ImGui::Spacing();
                EditorTheme::heading("Build output", 18.0f);
                ImGui::SameLine();
                if (ImGui::Button("Copy Output")) {
                    const auto text = result.message + "\n" + result.output;
                    clipboardFeedback = SDL_SetClipboardText(text.c_str()) ? "Copied" : SDL_GetError();
                }
                if (!clipboardFeedback.empty()) {
                    ImGui::SameLine();
                    ImGui::TextUnformatted(clipboardFeedback.c_str());
                }
                const float height = ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing() * 2;
                ImGui::InputTextMultiline("##BuildOutput", outputBuffer.data(), outputBuffer.size(),
                    ImVec2(-1, height > 100.0f ? height : 100.0f), ImGuiInputTextFlags_ReadOnly);
                if (ImGui::Button("Back to Projects")) {
                    running = false;
                }
                if (!result.success) {
                    ImGui::SameLine();
                    if (ImGui::Button("Retry")) {
                        startBuild();
                    }
                }
                if (!building && canOpen) {
                    ImGui::SameLine();
                    const char* label = result.success ? "Open Game" :
                        (hasLibrary ? "Open Previous Build" : "Open Without Gameplay");
                    if (ImGui::Button(label)) {
                        choice = BuildScreenChoice::OpenProject;
                        running = false;
                    }
                }
            }
        }
        ImGui::End();
        SDL_SetRenderDrawColor(renderer.get(), 22, 21, 26, 255);
        SDL_RenderClear(renderer.get());
        editor.render();
        SDL_RenderPresent(renderer.get());
        if (!vsync) {
            SDL_Delay(16);
        }
    }
    return choice;
}

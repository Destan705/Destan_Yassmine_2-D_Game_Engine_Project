#include "project_selector.h"
#include "project_creator.h"
#include "project_config.h"
#include "editor.h"

#include <SDL3/SDL.h>
#include "imgui.h"
#include "imgui_impl_sdl3.h"

#include <array>
#include <cfloat>
#include <memory>
#include <stdexcept>
#include <string>

namespace {

// Keep the startup screen's SDL lifetime separate from the engine
struct VideoSession {
    ~VideoSession() { SDL_Quit(); }
};

// The name is a single folder name, not another path
bool isValidProjectName(const std::string& name) {
    if (name.empty() || name == "." || name == ".." ||
        name.back() == ' ' || name.back() == '.') {
        return false;
    }

    if (name.find_first_of("/\\:<>\"|?*") != std::string::npos) {
        return false;
    }

    for (unsigned char character : name) {
        if (character < 32) {
            return false;
        }
    }

    return true;
}

// Make sure a selected project can be opened before leaving the startup screen
std::filesystem::path validateProject(const std::filesystem::path& projectRoot) {
    if (projectRoot.empty() || !std::filesystem::is_directory(projectRoot)) {
        throw std::runtime_error("Project directory does not exist: " + projectRoot.string());
    }

    const auto selectedRoot = std::filesystem::canonical(projectRoot);
    loadProjectConfig(selectedRoot / "assets", selectedRoot / "project.json");
    return selectedRoot;
}

}

std::optional<std::filesystem::path> selectProject() {
    // We only need video here since no game or assets have been selected yet
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        const std::string error = SDL_GetError();
        SDL_Quit();
        throw std::runtime_error("Could not initialize project selector: " + error);
    }
    VideoSession videoSession;

    // These are destroyed in reverse order so ImGui dies before the renderer and window
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("2D Game Engine - Projects", 900, 540,
                         SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY),
        SDL_DestroyWindow);
    if (window == nullptr) {
        throw std::runtime_error(std::string("Could not create project window: ") + SDL_GetError());
    }
    SDL_SetWindowMinimumSize(window.get(), 640, 400);

    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    if (renderer == nullptr) {
        throw std::runtime_error(std::string("Could not create project renderer: ") + SDL_GetError());
    }
    const bool vsyncEnabled = SDL_SetRenderVSync(renderer.get(), 1);

    // Reuse our editor's ImGui context, theme and DPI handling without drawing scene panels
    Editor editor(window.get(), renderer.get());

    std::array<char, 256> projectName{};
    std::array<char, 4096> parentDirectory{};
    std::array<char, 4096> existingDirectory{};
    std::string errorMessage;
    std::optional<std::filesystem::path> selectedProject;
    bool running = true;

    while (running && !selectedProject.has_value()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // Forward input to ImGui just like the regular editor does
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
                 event.window.windowID == SDL_GetWindowID(window.get()))) {
                running = false;
            }
        }
        if (!running) {
            break;
        }

        editor.beginFrame();

        // Fill the startup window with a single ImGui panel
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                                       ImGuiWindowFlags_NoResize |
                                       ImGuiWindowFlags_NoMove |
                                       ImGuiWindowFlags_NoCollapse |
                                       ImGuiWindowFlags_NoSavedSettings;

        if (ImGui::Begin("##ProjectSelector", nullptr, flags)) {
            ImGui::TextUnformatted("2D Game Engine");
            ImGui::TextDisabled("Welcome - choose a project to get started");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::BeginTable("##ProjectActions", 2,
                                  ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_BordersInnerV)) {
                ImGui::TableNextColumn();
                ImGui::TextUnformatted("Create Project");
                ImGui::TextWrapped("Start a new game with an empty scene");
                ImGui::Spacing();
                ImGui::TextUnformatted("Project name");
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputTextWithHint("##ProjectName", "MyNewGame", projectName.data(), projectName.size());
                ImGui::TextUnformatted("Parent directory");
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputTextWithHint("##ParentDirectory", "Existing folder path", parentDirectory.data(), parentDirectory.size());

                if (ImGui::Button("Create Project", ImVec2(-FLT_MIN, 0))) {
                    errorMessage.clear();
                    try {
                        if (!isValidProjectName(projectName.data())) {
                            throw std::runtime_error("Enter a valid project folder name");
                        }
                        if (parentDirectory[0] == '\0') {
                            throw std::runtime_error("Enter an existing parent directory");
                        }

                        // ImGui text is UTF-8, so convert it to a filesystem path
                        const auto destination = std::filesystem::u8path(parentDirectory.data()) /
                                                 std::filesystem::u8path(projectName.data());
                        createProject(destination);
                        selectedProject = validateProject(destination);
                    } catch (const std::exception& e) {
                        errorMessage = e.what();
                    }
                }

                ImGui::TableNextColumn();
                ImGui::TextUnformatted("Open Project");
                ImGui::TextWrapped("Continue working on an existing game");
                ImGui::Spacing();
                ImGui::TextUnformatted("Project directory");
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputTextWithHint("##ExistingDirectory", "Folder containing project.json", existingDirectory.data(), existingDirectory.size());

                if (ImGui::Button("Open Project", ImVec2(-FLT_MIN, 0))) {
                    errorMessage.clear();
                    try {
                        selectedProject = validateProject(std::filesystem::u8path(existingDirectory.data()));
                    } catch (const std::exception& e) {
                        errorMessage = e.what();
                    }
                }
                ImGui::EndTable();
            }

            // Keep errors visible so users can fix the path and try again
            if (!errorMessage.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f), "Could not select project");
                ImGui::TextWrapped("%s", errorMessage.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Button("Open Sample Game")) {
                // An empty but selected path tells the engine to use its built-in assets
                selectedProject = std::filesystem::path{};
            }
            ImGui::SameLine();
            if (ImGui::Button("Exit")) {
                running = false;
                selectedProject.reset();
            }
        }
        ImGui::End();

        SDL_SetRenderDrawColor(renderer.get(), 22, 21, 26, 255);
        SDL_RenderClear(renderer.get());
        editor.render();
        SDL_RenderPresent(renderer.get());
        if (!vsyncEnabled) {
            SDL_Delay(16);
        }
    }

    // All startup resources are released before main starts the engine
    return selectedProject;
}

#include "project_selector.h"
#include "project_creator.h"
#include "project_config.h"
#include "project_preferences.h"
#include "editor.h"
#include "editor_theme.h"

#include <SDL3/SDL.h>
#include "imgui.h"
#include "imgui_impl_sdl3.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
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
std::filesystem::path validateProject(const std::filesystem::path& projectRoot, bool build = false) {
    if (projectRoot.empty() || !std::filesystem::is_directory(projectRoot)) {
        throw std::runtime_error("Project directory does not exist: " + projectRoot.string());
    }

    const auto selectedRoot = std::filesystem::canonical(projectRoot);
    loadProjectConfig(selectedRoot / "assets", selectedRoot / "project.json", !build);
    if (build && !std::filesystem::is_regular_file(selectedRoot / "CMakeLists.txt")) {
        throw std::runtime_error("Project has no CMakeLists.txt; create or migrate a gameplay project first");
    }
    return selectedRoot;
}

// Convert a filesystem path to the UTF-8 text expected by ImGui and SDL
std::string pathText(const std::filesystem::path& path) {
    const auto text = path.generic_u8string();
    return std::string(text.begin(), text.end());
}

using PathBuffer = std::array<char, 4096>;

// Don't silently cut off a path that is too long for the input field
void fillPathInput(PathBuffer& input, const std::filesystem::path& path) {
    const std::string text = pathText(path);
    if (text.size() >= input.size()) {
        throw std::runtime_error("Selected path is too long for the input field");
    }
    std::memcpy(input.data(), text.c_str(), text.size() + 1);
}

enum class FolderTarget { Create, Open };

struct FolderDialog {
    // Only the main thread changes pending, target and defaultLocation
    bool pending = false;
    FolderTarget target = FolderTarget::Create;
    std::string defaultLocation;

    // The callback and the main thread share these values under the mutex
    std::mutex mutex;
    bool ready = false;
    PathBuffer result{};
    std::array<char, 1024> error{};

    // On an unexpected exit, keep the window and callback data alive until SDL responds
    ~FolderDialog() {
        while (pending) {
            {
                std::lock_guard lock(mutex);
                if (ready) {
                    break;
                }
            }
            SDL_PumpEvents();
            SDL_Delay(16);
        }
    }
};

// SDL may call this on another thread, so don't touch ImGui or the input fields here
void SDLCALL folderSelected(void* userdata, const char* const* filelist, int) {
    auto& dialog = *static_cast<FolderDialog*>(userdata);
    std::lock_guard lock(dialog.mutex);

    // SDL owns the returned strings, so copy the result before the callback returns
    if (filelist == nullptr) {
        const char* error = SDL_GetError();
        SDL_strlcpy(dialog.error.data(), error && *error ? error : "Could not open folder dialog", dialog.error.size());
    } else if (filelist[0] != nullptr) {
        if (SDL_strlcpy(dialog.result.data(), filelist[0], dialog.result.size()) >= dialog.result.size()) {
            dialog.result[0] = '\0';
            SDL_strlcpy(dialog.error.data(), "Selected folder path is too long", dialog.error.size());
        }
    }
    // An empty list means the user canceled, so leave both buffers empty
    dialog.ready = true;
}

void browseForFolder(FolderDialog& dialog, FolderTarget target, SDL_Window* window, const PathBuffer& input) {
    if (dialog.pending) {
        return;
    }

    // Start from the current input only if it names an existing directory
    dialog.defaultLocation.clear();
    try {
        const auto path = std::filesystem::u8path(input.data());
        if (std::filesystem::is_directory(path)) {
            dialog.defaultLocation = pathText(std::filesystem::canonical(path));
        }
    } catch (const std::exception&) {
        // An invalid typed path should not stop the user from browsing
    }

    {
        std::lock_guard lock(dialog.mutex);
        dialog.ready = false;
        dialog.result.fill('\0');
        dialog.error.fill('\0');
    }
    dialog.target = target;
    dialog.pending = true;

    // Don't hold the mutex here because SDL can also call back on this thread
    SDL_ShowOpenFolderDialog(folderSelected, &dialog, window,
        dialog.defaultLocation.empty() ? nullptr : dialog.defaultLocation.c_str(), false);
}

void applyFolderResult(FolderDialog& dialog, PathBuffer& parentDirectory,
                       PathBuffer& existingDirectory, std::string& errorMessage) {
    if (!dialog.pending) {
        return;
    }
    std::lock_guard lock(dialog.mutex);
    if (!dialog.ready) {
        return;
    }

    // Only the main thread updates the inputs once the callback has finished
    dialog.pending = false;
    if (dialog.error[0] != '\0') {
        errorMessage = dialog.error.data();
    } else if (dialog.result[0] != '\0') {
        auto& input = dialog.target == FolderTarget::Create ? parentDirectory : existingDirectory;
        input = dialog.result;
        errorMessage.clear();
    }
}

// Leave room for a Browse button beside the existing editable path input
bool drawPathInput(const char* label, const char* hint, PathBuffer& input) {
    ImGui::PushID(label);
    const auto& style = ImGui::GetStyle();
    const float buttonWidth = ImGui::CalcTextSize("Browse").x + style.FramePadding.x * 2.0f;
    ImGui::SetNextItemWidth(std::max(1.0f, ImGui::GetContentRegionAvail().x - buttonWidth - style.ItemSpacing.x));
    ImGui::InputTextWithHint("##Path", hint, input.data(), input.size());
    ImGui::SameLine();
    const bool clicked = ImGui::Button("Browse");
    ImGui::PopID();
    return clicked;
}

// Preferences are optional, so report a save error without blocking project access
void persistPreferences(const ProjectPreferences& preferences, const std::filesystem::path& filePath,
                        std::string& warningMessage) {
    if (filePath.empty()) {
        return;
    }
    try {
        savePreferences(preferences, filePath);
        warningMessage.clear();
    } catch (const std::exception& e) {
        warningMessage = std::string("Could not save project preferences: ") + e.what();
        // A successful project selection closes this screen, so also report it in the terminal
        std::cerr << "[WARNING] " << warningMessage << '\n';
    }
}

}

std::optional<ProjectSelection> selectProject(const std::filesystem::path& preferredProject,
                                              const std::string& feedback) {
    // We only need video here since no game or assets have been selected yet
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        const std::string error = SDL_GetError();
        SDL_Quit();
        throw std::runtime_error("Could not initialize project selector: " + error);
    }
    VideoSession videoSession;

    // These are destroyed in reverse order so ImGui dies before the renderer and window
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("2D Game Engine - Projects", 900, 640,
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
    PathBuffer parentDirectory{};
    PathBuffer existingDirectory{};
    std::string errorMessage = feedback;
    std::string warningMessage;
    std::optional<ProjectSelection> selectedProject;
    bool running = true;
    bool closeRequested = false;
    // Declared after the Editor so any active dialog finishes before the window is destroyed
    FolderDialog dialog;

    ProjectPreferences preferences;
    std::filesystem::path preferencesPath;
    try {
        preferencesPath = getProjectPreferencesPath();
        preferences = loadPreferences(preferencesPath);
        fillPathInput(parentDirectory, preferences.lastCreateDirectory);
        fillPathInput(existingDirectory, preferences.lastOpenDirectory);
    } catch (const std::exception& e) {
        // Missing history is fine, and malformed history should not stop the editor from opening
        preferences = ProjectPreferences{};
        parentDirectory.fill('\0');
        existingDirectory.fill('\0');
        warningMessage = std::string("Could not load project preferences: ") + e.what();
        std::cerr << "[WARNING] " << warningMessage << '\n';
    }

    if (!preferredProject.empty()) {
        try {
            fillPathInput(existingDirectory, preferredProject);
        } catch (const std::exception& e) {
            errorMessage = e.what();
        }
    }

    // Both the Open button and recent entries go through the same validation and history update
    const auto openProject = [&](const std::filesystem::path& path, bool build = false) {
        const auto root = validateProject(path, build);
        preferences.lastOpenDirectory = root;
        addRecentProject(preferences, root);
        persistPreferences(preferences, preferencesPath, warningMessage);
        selectedProject = ProjectSelection{root, build};
    };

    while (running && !selectedProject.has_value()) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            // Forward input to ImGui just like the regular editor does
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
                 event.window.windowID == SDL_GetWindowID(window.get()))) {
                closeRequested = true;
            }
        }

        applyFolderResult(dialog, parentDirectory, existingDirectory, errorMessage);
        // Wait for the native dialog to return before destroying its parent window
        if (closeRequested && !dialog.pending) {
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
            EditorTheme::heading("2D Game Engine", 23.0f);
            ImGui::TextWrapped("Choose a project to get started.");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // Prevent another dialog, project selection or exit while SDL is still browsing
            ImGui::BeginDisabled(dialog.pending || closeRequested);
            const int columns = ImGui::GetContentRegionAvail().x >= 40 * ImGui::GetFontSize() ? 2 : 1;
            if (ImGui::BeginTable("##ProjectActions", columns,
                                  ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_BordersInnerV)) {
                ImGui::TableNextColumn();
                EditorTheme::heading("Create Project", 18.0f);
                ImGui::TextWrapped("Start a new game with an empty scene");
                ImGui::Spacing();
                ImGui::TextUnformatted("Project name");
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputTextWithHint("##ProjectName", "MyNewGame", projectName.data(), projectName.size());
                ImGui::TextUnformatted("Parent directory");
                if (drawPathInput("##ParentDirectory", "Existing folder path", parentDirectory)) {
                    browseForFolder(dialog, FolderTarget::Create, window.get(), parentDirectory);
                }

                if (ImGui::Button("Create Project", ImVec2(-FLT_MIN, 0)) && !dialog.pending) {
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
                        const auto root = validateProject(destination);
                        preferences.lastCreateDirectory = root.parent_path();
                        addRecentProject(preferences, root);
                        persistPreferences(preferences, preferencesPath, warningMessage);
                        selectedProject = ProjectSelection{root, false};
                    } catch (const std::exception& e) {
                        errorMessage = e.what();
                    }
                }

                ImGui::TableNextColumn();
                EditorTheme::heading("Open Project", 18.0f);
                ImGui::TextWrapped("Continue working on an existing game");
                ImGui::Spacing();
                ImGui::TextUnformatted("Project directory");
                if (drawPathInput("##ExistingDirectory", "Folder containing project.json", existingDirectory)) {
                    browseForFolder(dialog, FolderTarget::Open, window.get(), existingDirectory);
                }

                if (ImGui::Button("Open Project", ImVec2(-FLT_MIN, 0)) && !dialog.pending) {
                    errorMessage.clear();
                    try {
                        openProject(std::filesystem::u8path(existingDirectory.data()));
                    } catch (const std::exception& e) {
                        errorMessage = e.what();
                    }
                }
                if (ImGui::Button("Build & Open", ImVec2(-FLT_MIN, 0)) && !dialog.pending) {
                    errorMessage.clear();
                    try {
                        openProject(std::filesystem::u8path(existingDirectory.data()), true);
                    } catch (const std::exception& e) {
                        errorMessage = e.what();
                    }
                }
                ImGui::EndTable();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            EditorTheme::heading("Recent Projects", 18.0f);
            ImGui::SameLine();
            ImGui::TextDisabled("(%zu/5)", preferences.recentProjects.size());
            if (preferences.recentProjects.empty()) {
                ImGui::TextDisabled("No recent projects yet");
            }

            // Defer changes to the vector until after drawing all of its entries
            std::optional<std::filesystem::path> recentToOpen;
            bool recentBuild = false;
            std::optional<std::filesystem::path> recentToRemove;
            if (!preferences.recentProjects.empty() && ImGui::BeginTable("##RecentProjects", 4,
                    ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg)) {
                ImGui::TableSetupColumn("Project", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Open", ImGuiTableColumnFlags_WidthFixed);
                ImGui::TableSetupColumn("Build", ImGuiTableColumnFlags_WidthFixed);
                ImGui::TableSetupColumn("Remove", ImGuiTableColumnFlags_WidthFixed);
                for (std::size_t i = 0; i < preferences.recentProjects.size(); ++i) {
                    const auto& path = preferences.recentProjects[i];
                    const auto name = pathText(path.filename());
                    const auto fullPath = pathText(path);
                    ImGui::PushID(static_cast<int>(i));
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(name.empty() ? fullPath.c_str() : name.c_str());
                    ImGui::TextWrapped("%s", fullPath.c_str());
                    ImGui::TableNextColumn();
                    if (ImGui::Button("Open") && !dialog.pending) {
                        recentToOpen = path;
                    }
                    ImGui::TableNextColumn();
                    if (ImGui::Button("Build & Open") && !dialog.pending) {
                        recentToOpen = path;
                        recentBuild = true;
                    }
                    ImGui::TableNextColumn();
                    if (ImGui::Button("Remove") && !dialog.pending) {
                        recentToRemove = path;
                    }
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            if (recentToRemove.has_value()) {
                removeRecentProject(preferences, *recentToRemove);
                persistPreferences(preferences, preferencesPath, warningMessage);
            }
            if (recentToOpen.has_value()) {
                errorMessage.clear();
                try {
                    openProject(*recentToOpen, recentBuild);
                } catch (const std::exception& e) {
                    errorMessage = e.what();
                }
            }

            // Keep errors visible so users can fix the path and try again
            if (!errorMessage.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.45f, 1.0f), "Could not select project");
                ImGui::TextWrapped("%s", errorMessage.c_str());
            }

            if (!warningMessage.empty()) {
                ImGui::TextWrapped("%s", warningMessage.c_str());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (ImGui::Button("Open Sample Game") && !dialog.pending) {
                // An empty but selected path tells the engine to use its built-in assets
                selectedProject = ProjectSelection{};
            }
            ImGui::SameLine();
            if (ImGui::Button("Exit") && !dialog.pending) {
                running = false;
                selectedProject.reset();
            }
            ImGui::EndDisabled();
            if (dialog.pending) {
                ImGui::TextDisabled("Close or finish the folder dialog to continue");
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

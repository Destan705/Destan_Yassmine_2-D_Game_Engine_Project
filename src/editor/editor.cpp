#include "editor.h"
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#include "platform.h"
#include "logger.h"
#include "editor_dpi_scale.h"
#include "editor_theme.h"
#include "editor_icon_button.h"
#include "editor_toolbar_policy.h"
#include "input.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>

namespace {
std::string pathText(const std::filesystem::path& path) {
    const auto utf8 = path.generic_u8string();
    return {utf8.begin(), utf8.end()};
}
} // namespace

Editor::Editor(SDL_Window* window, SDL_Renderer* renderer, bool captureLogs) {

    sdlRenderer = renderer;
    editorWindow = window;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    // Fonts belong to this ImGui context, shared by all its panels.
    if (const char* base = SDL_GetBasePath()) {
        const std::string directory(base);
        const std::filesystem::path root(std::u8string(directory.begin(), directory.end()));
        const auto fonts = root / "editor_resources" / "fonts";
        auto loadFont = [&](const char* file) -> ImFont* {
            const auto path = fonts / file;
            std::error_code error;
            if (!std::filesystem::is_regular_file(path, error)) { return nullptr; }
            return ImGui::GetIO().Fonts->AddFontFromFileTTF(pathText(path).c_str(), 16.0f);
        };
        if (loadFont("Inter_400Regular.ttf")) {
            loadFont("Inter_700Bold.ttf");
        }
    }
    // Record original dimensions once. Rebuild from them on every DPI change
    // instead of repeatedly scaling already-scaled styles.
    EditorTheme::apply(ImGui::GetStyle());
    unscaledStyle = ImGui::GetStyle();
    updateDpiScale();

    // Initialize ImGui backends.
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    // The build screen gets its output from BuildResult, not the scene console
    if (captureLogs) {
        logListenerId = subscribeToLog([this](logger_level level, const std::string& message) {
            logBuffer.add(level, message);
        });
    }
}

Editor::~Editor() {

    unsubscribeFromLog(logListenerId);

    // SDL texture must die while SDL_Renderer is still alive.
    if (sceneTexture != nullptr) {
        SDL_DestroyTexture(sceneTexture);
        sceneTexture = nullptr;
    }

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}


// Start a new ImGui frame.

void Editor::beginFrame() {
    // Monitor transitions and Windows scale changes are picked up before UI draw.
    updateDpiScale();
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}


// Render the editor windows.

void Editor::render() {
    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), sdlRenderer);
}


// Draw all editor panels

SceneFileCommand Editor::drawPanels(EditorState& editorState, Scene& scene, AssetManager& assetManager, const BehaviorRegistry& behaviorRegistry) {
    layoutRegions = EditorLayout::calculate(*ImGui::GetMainViewport());
    SceneFileCommand fileCommand{};

    EditorLayout::place(layoutRegions.toolbar);
    if (ImGui::Begin("##EditorToolbar", nullptr,
                     EditorLayout::barFlags | ImGuiWindowFlags_MenuBar)) {
        const bool dialogOpen = sceneFilePanel.isModalInteractionActive();
        const bool canEditFiles = EditorToolbarPolicy::canUseSceneFiles(editorState, dialogOpen);
        const bool canPlay = EditorToolbarPolicy::canTogglePlayback(editorState, dialogOpen);
        const bool canStop = EditorToolbarPolicy::canStop(editorState, dialogOpen);
        const bool canBuild = canEditFiles && editorState.isBuildAvailable();

        // Both the top menu and toolbar use the existing scene-file command flow.
        const auto openSceneDialog = [&]() { sceneFilePanel.requestOpenDialog(); };
        const auto saveScene = [&]() {
            if (editorState.getCurrentScenePath().has_value()) {
                fileCommand.type = SceneFileCommandType::Save;
            } else {
                sceneFilePanel.requestSaveAsDialog();
            }
        };
        const auto saveSceneAs = [&]() { sceneFilePanel.requestSaveAsDialog(); };
        // The engine applies Play / Stop at the next frame boundary (PlaySession).
        const auto togglePlay = [&]() { editorState.togglePlayPause(); };

        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                ImGui::BeginDisabled(!canEditFiles);
                if (ImGui::MenuItem("New Scene...")) { sceneFilePanel.requestOpenDialog(true); }
                if (ImGui::MenuItem("Open Scene...")) { openSceneDialog(); }
                if (ImGui::MenuItem("Save Scene")) { saveScene(); }
                if (ImGui::MenuItem("Save Scene As...")) { saveSceneAs(); }
                ImGui::EndDisabled();
                ImGui::Separator();
                const auto currentPath = editorState.getCurrentScenePath();
                if (currentPath.has_value()) {
                    ImGui::TextDisabled("Current: %s", pathText(*currentPath).c_str());
                } else {
                    ImGui::TextDisabled("Current: Untitled");
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Project")) {
                if (ImGui::MenuItem("Build Game", nullptr, false, canBuild)) {
                    fileCommand.type = SceneFileCommandType::Build;
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("View")) {
                bool showColliders = editorState.getShowColliders();
                if (ImGui::MenuItem("Show Collider Bounds", nullptr, &showColliders)) {
                    editorState.setShowColliders(showColliders);
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Help")) {
                ImGui::TextDisabled("F1: Play, then Pause / Resume");
                ImGui::TextDisabled("Stop button: end Play and restore the edited scene");
                ImGui::TextDisabled("Editing and Open/Save work only after Stop");
                ImGui::TextDisabled("Click Scene View to focus gameplay input");
                ImGui::EndMenu();
            }
            ImGui::EndMenuBar();
        }

        // File tools on the left, playback in the middle, project actions on the right.
        // On small windows the menus retain the secondary controls.
        using namespace EditorIconButton;
        const float width = ImGui::GetContentRegionAvail().x;
        const float start = ImGui::GetCursorPosX();
        const auto& style = ImGui::GetStyle();
        const float gap = style.ItemSpacing.x;
        const float side = std::max(ImGui::GetFrameHeight(), ImGui::GetFontSize() * 1.85f);
        const float buildWidth = ImGui::CalcTextSize("Build Game").x + 2 * style.FramePadding.x;
        const bool compact = EditorDpi::compactToolbar(width, style.FontScaleDpi);
        if (!compact) {
            ImGui::BeginDisabled(!canEditFiles);
            if (draw("##OpenScene", Icon::Open, "Open Scene...")) { openSceneDialog(); }
            ImGui::SameLine();
            if (draw("##SaveScene", Icon::Save, "Save Scene")) { saveScene(); }
            ImGui::SameLine();
            if (draw("##SaveAsScene", Icon::SaveAs, "Save Scene As...")) { saveSceneAs(); }
            ImGui::EndDisabled();
            const std::string name = scene.getSceneName();
            if (ImGui::CalcTextSize(name.c_str()).x < width * 0.5f - 5 * (side + gap)) {
                ImGui::SameLine(0, gap * 2);
                ImGui::AlignTextToFramePadding();
                EditorTheme::heading(name.c_str());
            }
            ImGui::SameLine(start + (width - 2 * side - gap) * 0.5f);
        }
        ImGui::BeginDisabled(!canPlay);
        EditorTheme::pushPlaybackButton(!editorState.isSimulating());
        const bool clicked = draw("##PlayPause", editorState.isSimulating() ? Icon::Pause : Icon::Play,
            editorState.isSimulating() ? "Pause (F1)" : editorState.isEditMode() ? "Play (F1)" : "Resume (F1)");
        EditorTheme::popButton();
        ImGui::EndDisabled();
        if (clicked) { togglePlay(); }
        ImGui::SameLine();
        ImGui::BeginDisabled(!canStop);
        const bool stop = draw("##Stop", Icon::Stop, "Stop and restore the edited scene");
        ImGui::EndDisabled();
        if (stop) { editorState.stop(); }

        if (width > 3 * (side + gap) + buildWidth) {
            ImGui::SameLine(start + width - buildWidth - gap - side);
            const bool visible = editorState.getShowColliders();
            if (draw("##ColliderOverlay", Icon::Colliders, visible ? "Hide Collider Bounds" : "Show Collider Bounds", visible)) {
                editorState.setShowColliders(!visible);
            }
            ImGui::SameLine();
            ImGui::BeginDisabled(!canBuild);
            EditorTheme::pushPrimaryButton();
            if (ImGui::Button("Build Game", ImVec2(buildWidth, side))) {
                fileCommand.type = SceneFileCommandType::Build;
            }
            EditorTheme::popButton();
            ImGui::EndDisabled();
        }

        // These modals share the toolbar's stable ImGui ID context.
        // The engine still applies commands at the safe end-of-frame boundary.
        SceneFileCommand modalCommand = sceneFilePanel.draw(editorState);
        if (modalCommand.type != SceneFileCommandType::None) {
            fileCommand = std::move(modalCommand);
        }
    }
    ImGui::End();

    EditorLayout::place(layoutRegions.hierarchy);
    std::string hierarchyFeedback;
    hierarchyPanel.draw(editorState, &scene, behaviorRegistry, hierarchyFeedback);
    if (!hierarchyFeedback.empty()) {
        sceneFilePanel.setFeedbackMessage(hierarchyFeedback);
    }

    EditorLayout::place(layoutRegions.inspector);
    inspectorPanel.draw(editorState, scene, assetManager, behaviorRegistry);

    EditorLayout::place(layoutRegions.console);
    consolePanel.draw(logBuffer, editorState);

    // Step 2's render target and viewport coordinate handling are unchanged.
    EditorLayout::place(layoutRegions.scene);
    sceneViewportGeometry = {};
    sceneImageHovered = false;
    bool sceneFocused = false;
    if (ImGui::Begin("Scene View", nullptr,
                     EditorLayout::panelFlags | ImGuiWindowFlags_NoScrollbar |
                     ImGuiWindowFlags_NoScrollWithMouse)) {
        const ImVec2 available = ImGui::GetContentRegionAvail();
        const float displayWidth = std::max(1.0f, available.x);
        const float displayHeight = std::max(1.0f, available.y);

        const ImVec2 framebufferScale = ImGui::GetIO().DisplayFramebufferScale;
        const float scaleX = framebufferScale.x > 0.0f ? framebufferScale.x : 1.0f;
        const float scaleY = framebufferScale.y > 0.0f ? framebufferScale.y : 1.0f;
        const int pixelWidth = std::clamp(
            static_cast<int>(std::ceil(displayWidth * scaleX)), 1, 8192);
        const int pixelHeight = std::clamp(
            static_cast<int>(std::ceil(displayHeight * scaleY)), 1, 8192);

        if (ensureSceneTexture(pixelWidth, pixelHeight)) {
            const ImTextureID id = static_cast<ImTextureID>(
                reinterpret_cast<std::uintptr_t>(sceneTexture));
            ImGui::Image(ImTextureRef(id), ImVec2(displayWidth, displayHeight));

            const ImVec2 imageOrigin = ImGui::GetItemRectMin();
            const ImVec2 imageSize = ImGui::GetItemRectSize();
            sceneViewportGeometry = {imageOrigin.x, imageOrigin.y,
                                     imageSize.x, imageSize.y,
                                     sceneTextureWidth, sceneTextureHeight};
            sceneImageHovered = ImGui::IsItemHovered();
            if (sceneImageHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                ImGui::SetWindowFocus();
            }
            sceneFocused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
        } else {
            ImGui::TextWrapped("Scene viewport unavailable: %s", sceneTextureError.c_str());
        }
    }
    ImGui::End();

    setGameplayViewportActive(sceneFocused);

    EditorLayout::place(layoutRegions.status);
    if (ImGui::Begin("##EditorStatus", nullptr, EditorLayout::barFlags)) {
        const SimulationState status = editorState.getSimulationState();
        ImGui::TextColored(EditorTheme::playbackText(!editorState.isSimulating()), "%s",
                           status == SimulationState::Edit    ? "Editing"
                           : status == SimulationState::Paused ? "Paused (Play)"
                                                               : "Playing");
        if (editorState.isDirty()) {
            ImGui::SameLine();
            ImGui::TextColored(EditorTheme::warningText(), "| Unsaved changes");
        }
        if (const auto path = editorState.getCurrentScenePath()) {
            const auto file = pathText(path->filename());
            if (ImGui::CalcTextSize(file.c_str()).x < ImGui::GetWindowWidth() * 0.30f) {
                ImGui::SameLine();
                ImGui::TextDisabled("  /  %s", file.c_str());
                if (ImGui::IsItemHovered()) { ImGui::SetTooltip("%s", pathText(*path).c_str()); }
            }
        }
        const std::string& feedback = sceneFilePanel.getFeedbackMessage();
        if (!feedback.empty()) {
            ImGui::SameLine();
            ImGui::TextDisabled("|");
            ImGui::SameLine();
            ImGui::TextUnformatted(feedback.c_str());
            if (ImGui::IsItemHovered()) { ImGui::SetTooltip("%s", feedback.c_str()); }
        }
    }
    ImGui::End();

    return fileCommand;
}

void Editor::drawStatsPanel(const StatsSnapshot& stats) {
    EditorLayout::place(layoutRegions.statistics);
    statsPanel.draw(stats);
}


// Scene File panel helpers.

void Editor::setSceneFileFeedback(const std::string& message) {
    sceneFilePanel.setFeedbackMessage(message);
}

bool Editor::isStandaloneSaveRequested() const {
    return sceneFilePanel.isModalInteractionActive();
}

bool Editor::ensureSceneTexture(int width, int height) {
    if (sceneTexture != nullptr && sceneTextureWidth == width && sceneTextureHeight == height) {
        return true;
    }

    SDL_Texture* newTexture = SDL_CreateTexture(
        sdlRenderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, width, height);
    if (newTexture == nullptr) {
        sceneTextureError = SDL_GetError();
        return sceneTexture != nullptr; // Keep old frame if resizing fails.
    }

    SDL_SetTextureScaleMode(newTexture, SDL_SCALEMODE_LINEAR);
    SDL_SetTextureBlendMode(newTexture, SDL_BLENDMODE_NONE);
    if (sceneTexture != nullptr) {
        SDL_DestroyTexture(sceneTexture);
    }
    sceneTexture = newTexture;
    sceneTextureWidth = width;
    sceneTextureHeight = height;
    sceneTextureError.clear();
    return true;
}

SDL_Texture* Editor::getSceneTexture() const {
    return sceneTexture;
}

std::optional<std::pair<float, float>> Editor::getSceneMousePosition() const {
    if (!sceneImageHovered) {
        return std::nullopt;
    }
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    return sceneViewportGeometry.screenToScene(mouse.x, mouse.y);
}


// Dynamic DPI adjustment is editor-only. Scene/world dimensions are unchanged.
void Editor::updateDpiScale() {
    const float detected = SDL_GetWindowDisplayScale(editorWindow);
    const float next = EditorDpi::normalizedScale(
        detected, appliedDpiScale > 0.0f ? appliedDpiScale : 1.0f);
    if (!EditorDpi::scaleChanged(appliedDpiScale, next)) {
        return;
    }

    ImGuiStyle& style = ImGui::GetStyle();
    style = unscaledStyle;
    style.ScaleAllSizes(next);
    // ImGui 1.92 supports DPI-aware font rasterization at runtime.
    style.FontScaleDpi = unscaledStyle.FontScaleDpi * next;
    appliedDpiScale = next;
}

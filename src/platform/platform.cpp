#include "platform.h"
#include "logger.h"
#include "render_api.h"
#include "renderer.h"
#include <SDL3/SDL.h>
#include "asset_manager.h"
#ifdef ENGINE_EDITOR
#include "collider_overlay.h"
#endif
#include <iostream>
#include <memory>
#include <stdexcept>


SDL_Window* window = nullptr;
std::unique_ptr<Renderer> renderer = nullptr;
std::unique_ptr<AssetManager> assetManager = nullptr;
textureHandle currentTexture = 0;
//decides whether the game is built with the editor or without
#ifdef ENGINE_EDITOR
#include "editor.h"
std::unique_ptr<Editor> editor = nullptr;
#endif


bool initializePlatform() {
    // Initialize SDL Subsystems
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        logMessage(logger_level::Error,
                   "SDL could not initialize! SDL_Error: " + std::string(SDL_GetError()));
        SDL_Quit();
        return false;
    }
    if (!SDL_Init(SDL_INIT_AUDIO)) {
        logMessage(logger_level::Warning,
                   "SDL could not initialize! (continuing without sound) SDL_Error : " + std::string(SDL_GetError()));
    }
    logMessage(logger_level::Info, "SDL3 initialized successfully!");

    // Create a window
    SDL_WindowFlags windowFlags = SDL_WINDOW_RESIZABLE;
#ifdef ENGINE_EDITOR
    // Request native-density framebuffer on macOS/retina and Wayland.
    // Non-editor window flags remain unchanged.
    windowFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    windowFlags |= SDL_WINDOW_MAXIMIZED;
#endif
    window = SDL_CreateWindow("My SDL3 Window", 800, 600, windowFlags);

    if (window == nullptr) {
        logMessage(logger_level::Error,
                   "Window could not be created! SDL_Error: " + std::string(SDL_GetError()));
        SDL_Quit();
        return false;
    }
    logMessage(logger_level::Info, "Window created successfully!");

    // Open Renderer

    try {
        renderer = std::make_unique<Renderer>(window);

        std::filesystem::path assetRoot = getAssetRootPath();

        if (assetRoot.empty()) {
            throw std::runtime_error("Could not locate assets");
        }

        std::filesystem::path texturePath = assetRoot / "test.bmp";

        currentTexture = renderer->LoadTexture(texturePath.string().c_str());

        assetManager = std::make_unique<AssetManager>(*renderer, assetRoot);
        #ifdef ENGINE_EDITOR

        editor = std::make_unique<Editor>(window,renderer->getSDLRenderer());

        #endif
    } catch (const std::exception& e) {
        logMessage(logger_level::Error, e.what());
        shutdownPlatform();
        return false;
    }


    return true;
}

void beginFrame() {
    if (renderer == nullptr) {
        logMessage(logger_level::Warning, "Renderer is not initialized!");
        return;
    }
    // Clear the screen with a black color
    renderer->ClearScreen(Color{0, 0, 0, 255});
}

void drawFilledRect(Color rectColor, Bounds rectBounds) {
    // Draw a rectangle in the center of the screen
    renderer->DrawFilledRect(rectColor, rectBounds);
}

void drawTexture() {
    renderer->DrawTexture(currentTexture, Bounds{100.0f, 100.0f, 200.0f, 200.0f});
}

void presentFrame() {
    // Present the rendered frame on the screen
    renderer->Present();
}

void shutdownPlatform() {
    
    #ifdef ENGINE_EDITOR
    editor.reset();
    #endif

    //Destroy the asset manager first
    assetManager.reset();

    // Destroy the renderer 
    renderer.reset();

    // Destroy the window
    if (window != nullptr) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    // Quit SDL subsystems
    logMessage(logger_level::Info, "Engine is shutting down");
    SDL_Quit();

}
void renderPlatform(Scene& scene) {

    if (renderer == nullptr) {
        logMessage(logger_level::Warning, "Renderer is not initialized!");
        return;
    }

    renderer->ClearScreen(Color{255, 255, 255, 255});
    scene.render(*renderer);

    #ifdef ENGINE_EDITOR
    
    if(editor!=nullptr){
   
    editor->render();
    }

    #endif

    renderer->Present();
}
#ifdef ENGINE_EDITOR
void renderPlatform(Scene& scene, const EditorState& editorState, StatsSnapshot stats) {
    if (renderer == nullptr || editor == nullptr) {
        return;
    }
    SDL_Renderer* nativeRenderer = renderer->getSDLRenderer();
    SDL_Texture* sceneTarget = editor->getSceneTexture();

    // Draw the Scene AND the collider overlay to the offscreen target.
    if (sceneTarget != nullptr) {
        SDL_Texture* previousTarget = SDL_GetRenderTarget(nativeRenderer);
        if (SDL_SetRenderTarget(nativeRenderer, sceneTarget)) {
            renderer->ClearScreen(Color{37, 42, 52, 255});
            scene.render(*renderer);
            stats.spriteDrawCount = renderer->getSpriteDrawCount();
            drawColliderOverlay(*renderer, scene, editorState);
            SDL_SetRenderTarget(nativeRenderer, previousTarget);
        } else {
            // The ImGui frame can still draw and report the error in its panel.
            logMessage(logger_level::Error,
                       std::string("Failed to select Scene render target: ") + SDL_GetError());
            stats.spriteDrawCount = 0;
        }
    } else {
        stats.spriteDrawCount = 0;
    }

    // The SDL window now receives ONLY the editor, not raw Scene sprites.
    SDL_SetRenderTarget(nativeRenderer, nullptr);
    renderer->ClearScreen(Color{24, 27, 34, 255});
    editor->drawStatsPanel(stats);
    editor->render();
    renderer->Present(); // exactly one present per frame
}
#endif
  

textureHandle loadPlatformTexture(const char* filePath) {
    if (renderer == nullptr) {
        logMessage(logger_level::Warning, "Renderer is not initialized!");
        return 0;
    }

    textureHandle newTexture = renderer->LoadTexture(filePath);
    return newTexture;
}

std::filesystem::path getAssetRootPath() {

    #ifdef ENGINE_EDITOR

    return std::filesystem::path(ENGINE_EDITOR_ASSET_ROOT);

    #else

    const char* basePath = SDL_GetBasePath();

    if (basePath == nullptr) {
        logMessage(logger_level::Warning, std::string("Unable to fetch base path: ") + SDL_GetError());
        return {};
    }

    return std::filesystem::path(basePath) / "assets";

    #endif
}

AssetManager& getPlatformAssetManager() {
    if (assetManager == nullptr) {
        throw std::runtime_error("Platform asset manager is not initialized.");
    }
    return *assetManager;
}

void beginEditorFrame(){

    #ifdef ENGINE_EDITOR
    if (editor != nullptr) {
        editor->beginFrame();
    }
    #endif

}

#ifdef ENGINE_EDITOR
SceneFileCommand drawEditorPanels(Scene& scene, EditorState& editorState, const BehaviorRegistry& behaviorRegistry) {
    if (editor != nullptr && assetManager != nullptr) {
        return editor->drawPanels(editorState, scene, *assetManager, behaviorRegistry);
    }

    return {SceneFileCommandType::None, ""};
}

void setSceneFileFeedback(const std::string& message){
    if (editor != nullptr){
        editor->setSceneFileFeedback(message);
    }
}

bool isStandaloneSaveRequested() {
    if (editor != nullptr) {
        return editor->isStandaloneSaveRequested();
    }

    return false;
}
#endif


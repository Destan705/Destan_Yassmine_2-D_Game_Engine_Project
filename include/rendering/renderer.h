#pragma once
#include "rendertypes.h"
#include <SDL3/SDL.h>
#include <vector>
#include <utility>
#include <optional>
#include <cstddef>

class Renderer {
  public:
    explicit Renderer(SDL_Window* window);
    ~Renderer();
    // Copies would share native handles and destroy the same resources twice.
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void ClearScreen(const Color& color);

    void Present();

    void DrawFilledRect(const Color& color, const Bounds& bounds);

    textureHandle LoadTexture(const char* filePath);

    // bounds is the destination in the scene. src selects pixels from a sprite sheet.
    void DrawTexture(textureHandle textureHandle, const Bounds& bounds, std::optional<Bounds> src = std::nullopt);

    std::pair<float,float> getTextureDimensions(textureHandle texture);

    SDL_Renderer* getSDLRenderer() const;

    void DrawRectOutline(const Color& color, const Bounds& bounds);

    std::size_t getSpriteDrawCount() const;

  private:
    SDL_Renderer* renderer = nullptr;
    bool hasWarned = false;
    std::vector<SDL_Texture*> textures; // Handle zero is reserved for an invalid texture.
    std::size_t spriteDrawCount = 0;
};

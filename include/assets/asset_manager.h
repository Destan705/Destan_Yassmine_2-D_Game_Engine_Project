#pragma once
#include "rendertypes.h"
#include <unordered_map>
#include <filesystem>
#include <string>
#include <utility>
#include <cstddef>

class Renderer;

// The renderer owns the textures and must outlive this cache.
class AssetManager {
  public:
    explicit AssetManager(Renderer& renderer, std::filesystem::path assetRoot);

    textureHandle loadTexture(std::filesystem::path relativeAssetPath);

    // Scene files store portable asset paths. Handles only make sense in this renderer.
    std::string getPath(textureHandle handle) const;

    std::pair<int, int> getOriginalDimensions(textureHandle handle) const;

    std::size_t getCachedTextureCount() const;

  private:
    std::unordered_map<std::string, textureHandle> pathToHandle;

    std::unordered_map<textureHandle, std::string> handleToPath;

    Renderer& renderer;

    std::filesystem::path assetRoot;

    std::filesystem::path normalizePath(std::filesystem::path relativeAssetPath) const;
};

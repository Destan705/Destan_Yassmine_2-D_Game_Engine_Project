#pragma once
#include "asset_manager.h"
#include "scene.h"
#include <filesystem>
#include <memory>

class BehaviorRegistry;

class SceneSerializer {
  public:
    SceneSerializer() = default;
    SceneSerializer(const BehaviorRegistry& registry) : behaviorRegistry(&registry) {}

    // turns a file in to scene
    std::unique_ptr<Scene> load(std::filesystem::path filePath, AssetManager& assetManager);
    // turns a scene in to a file
    void save(const Scene& scene, const std::filesystem::path filePath,
              const AssetManager& assetManager);
    // Create only. Fail if the destination exists.
    void saveNew(const Scene& scene, const std::filesystem::path& filePath,
                 const AssetManager& assetManager) const;
    // makes an independent copy of a scene in memory (no files written),
    // with the same validation as save + load. Used by Play mode.
    std::unique_ptr<Scene> copy(const Scene& scene, AssetManager& assetManager) const;

  private: 

    const BehaviorRegistry* behaviorRegistry = nullptr;

};
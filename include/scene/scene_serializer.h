#pragma once
#include "asset_manager.h"
#include "scene.h"
#include <filesystem>
#include <memory>

class BehaviorRegistry;

class SceneSerializer {
  public:
    SceneSerializer() = default;
    // A supplied registry must outlive the serializer. It recreates behaviors on load and Play.
    SceneSerializer(const BehaviorRegistry& registry) : behaviorRegistry(&registry) {}

    std::unique_ptr<Scene> load(std::filesystem::path filePath, AssetManager& assetManager);
    void save(const Scene& scene, const std::filesystem::path filePath,
              const AssetManager& assetManager);
    // Create only. Fail if the destination exists.
    void saveNew(const Scene& scene, const std::filesystem::path& filePath,
                 const AssetManager& assetManager) const;
    // Play uses the same validation as a save/load round trip, entirely in memory.
    std::unique_ptr<Scene> copy(const Scene& scene, AssetManager& assetManager) const;

  private:
    const BehaviorRegistry* behaviorRegistry = nullptr;

};

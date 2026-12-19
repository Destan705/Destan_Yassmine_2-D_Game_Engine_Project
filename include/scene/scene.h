#pragma once
#include "entity.h"
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

class Scene {
  public:
    explicit Scene(std::string name);

    std::string getSceneName() const;

    // IDs are unique within this scene. A different scene can reuse the same IDs.
    Entity& createEntity();

    void update(float dt);

    // Entities draw in creation order, so later sprites can cover earlier ones.
    void render(Renderer&);

    const std::vector<std::unique_ptr<Entity>>& getEntities() const;

    // Erases immediately. During update or collision callbacks use requestRemove instead.
    bool removeEntity(std::uint64_t id);

    void requestRemove(std::uint64_t id);

    void applyPendingRemovals();

    // Results are borrowed. Removing the entity or destroying the scene invalidates them.
    Entity* findEntity(std::uint64_t id);

    // Return the first exact, case-sensitive match in scene order, or nullptr.
    Entity* findEntityByName(std::string_view name);

  private:
    std::string sceneName;
    std::vector<std::unique_ptr<Entity>> entities;
    std::uint64_t iDcounter = 1;
    std::vector<std::uint64_t> pendingRemovals;
};

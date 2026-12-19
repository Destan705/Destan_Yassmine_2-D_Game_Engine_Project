#include "scene.h"
#include <algorithm>

Scene::Scene(std::string name) {
    sceneName = name;
}

std::string Scene::getSceneName() const {
    return sceneName;
}

Entity& Scene::createEntity() {
    std::unique_ptr<Entity> entity = std::make_unique<Entity>(iDcounter);
    iDcounter++;
    entities.push_back(std::move(entity));
    return *entities.back();
}

void Scene::update(float dt) {
    for (auto& entity : entities) {
        entity->update(dt);
    }
}

void Scene::render(Renderer& renderer) {
    for (auto& entity : entities) {
        entity->render(renderer);
    }
}

const std::vector<std::unique_ptr<Entity>>& Scene::getEntities() const {
    return entities;
}

bool Scene::removeEntity(std::uint64_t id) {
    for (auto it = entities.begin(); it != entities.end(); ++it) {
        if ((*it)->getId() == id) {
            entities.erase(it);
            return true;
        }
    }
    return false;
}

void Scene::requestRemove(std::uint64_t id) {
    pendingRemovals.push_back(id);
}

// Process both scene requests by ID and flags set by behaviors on their owners.
void Scene::applyPendingRemovals() {
    for (auto& removal : pendingRemovals) {
        removeEntity(removal);
    }
    pendingRemovals.clear();

    entities.erase(std::remove_if(entities.begin(), entities.end(), [](const std::unique_ptr<Entity>& entity) {
        return entity->isRemovalRequested();
    }), entities.end());
}

Entity* Scene::findEntityByName(std::string_view name) {
    for (const auto& entity : entities) {
        if (entity->getName() == name) {
            return entity.get();
        }
    }
    return nullptr;
}

Entity* Scene::findEntity(std::uint64_t id) {
    for (const auto &entity: entities){
        if (entity->getId() == id){
            return entity.get();
        }
    }
    return nullptr;
}

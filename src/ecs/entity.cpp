#include "entity.h"

Entity::Entity(std::uint64_t id)
    : id(id) {}

std::uint64_t Entity::getId() const {
    return id;
}

void Entity::update(float deltaTime) {
    for (const auto& component : components) {
        component->update(deltaTime);
    }
}

void Entity::render(Renderer& renderer) {
    for (const auto& component : components) {
        component->render(renderer);
    }
}

const std::string& Entity::getName() const {
    return entityName;
}

void Entity::setName(const std::string& name) {
    entityName = name;
}

void Entity::requestRemoval() {
    removalRequested = true;
}

bool Entity::isRemovalRequested() const {
    return removalRequested;
}

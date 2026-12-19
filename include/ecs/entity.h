#pragma once

#include "component.h"
#include <cstdint>
#include <memory>
#include <type_traits>
#include <typeinfo>
#include <vector>
#include <string>

class Entity {

  public:
    explicit Entity(std::uint64_t id);

    ~Entity() = default;

    // Components keep an owner pointer, so the entity must keep a stable address.
    Entity(const Entity&) = delete;
    Entity& operator=(const Entity&) = delete;
    Entity(Entity&&) = delete;
    Entity& operator=(Entity&&) = delete;

    std::uint64_t getId() const;

    void update(float deltaTime);

    void render(Renderer& renderer);

    const std::string& getName() const;

    void setName(const std::string& name);

    // Look up the exact component type. Missing components return nullptr.
    template <typename T>
    T* getComponent() {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");
        for (const auto& component : components) {
            if (typeid(*component) == typeid(T)) {
                return static_cast<T*>(component.get());
            }
        }
        return nullptr;
    }

    // The entity owns the result. A second component of the same type is rejected.
    template <typename T, typename... Args>
    T& addComponent(Args&&... args) {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");
        if (getComponent<T>() != nullptr) {
            throw std::logic_error("This component already exists");
        }
        std::unique_ptr<T> newComponent = std::make_unique<T>(std::forward<Args>(args)...);
        newComponent->setOwner(*this);
        T& attachedComponent = *newComponent;
        components.push_back(std::move(newComponent));
        return attachedComponent;
    }

    template <typename T>
    bool removeComponent() {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from Component");
        for (auto it = components.begin(); it != components.end(); ++it) {
            if (typeid(**it) == typeid(T)) {
                components.erase(it);
                return true;
            }
        }
        return false;
    }

    void requestRemoval();

    bool isRemovalRequested() const;

  private:
    std::uint64_t id;

    std::vector<std::unique_ptr<Component>> components;

    std::string entityName;

    bool removalRequested = false;
};

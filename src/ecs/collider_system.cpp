#include "collider_system.h"
#include "scene.h"
#include <optional>
#include "entity.h"
#include "transform_component.h"
#include "collider_component.h"
#include <cmath>

namespace{
    struct rectangle
    {
        float left;
        float right;
        float top;
        float bottom;
    };

    // Touching edges have no shared area and do not count as an overlap.
    bool overlaps(const rectangle& rectangleA, const rectangle& rectangleB) {
        bool horizontalCheck = (rectangleA.right > rectangleB.left) && (rectangleA.left < rectangleB.right);
        bool verticalCheck = (rectangleA.bottom > rectangleB.top) && (rectangleA.top < rectangleB.bottom);
        return (horizontalCheck && verticalCheck);
    }

    std::optional<rectangle> getWorldBounds(Entity& entity) {
        TransformComponent* transformComponent = entity.getComponent<TransformComponent>();
        ColliderComponent* colliderComponent = entity.getComponent<ColliderComponent>();

        if (!transformComponent || !colliderComponent || !colliderComponent->isEnabled()) {
            return std::nullopt;
        }
        
        rectangle bounds;
        bounds.left = transformComponent->x + colliderComponent->getOffsetX();
        bounds.top = transformComponent->y + colliderComponent->getOffsetY();
        bounds.right = bounds.left + colliderComponent->getWidth();
        bounds.bottom = bounds.top + colliderComponent->getHeight();

        if (!std::isfinite(bounds.left) || !std::isfinite(bounds.top) || !std::isfinite(bounds.right) || !std::isfinite(bounds.bottom) ) {
            return std::nullopt;
        }

        if (bounds.right <= bounds.left || bounds.bottom <= bounds.top) {
            return std::nullopt;
        }

        return bounds;
    }

}

std::vector<ColliderSystem::CollisionPair> ColliderSystem::detectCollisions(Scene& scene) const {

    std::vector<CollisionPair> collidingEntities;

    const auto& sceneEntities = scene.getEntities();

    for (std::size_t i = 0; i < sceneEntities.size(); i++) {
        Entity& entityA = *sceneEntities[i];

        auto rectangleEntityA = getWorldBounds(entityA);

        if (!rectangleEntityA) {
            continue;
        }

        // Starting after i skips self-collisions and visits each unordered pair once.
        for (std::size_t j = i + 1; j < sceneEntities.size(); j++) {
            Entity& entityB = *sceneEntities[j];

            auto rectangleEntityB = getWorldBounds(entityB);

            if (!rectangleEntityB) {
                continue;
            }

            if (overlaps(*rectangleEntityA, *rectangleEntityB)) {
                collidingEntities.emplace_back(entityA.getId(), entityB.getId());
            }
        }
    }

    return collidingEntities;
}

std::size_t ColliderSystem::getValidColliderCount(Scene& scene) const {
    std::size_t colliderCounter = 0;

    for (const auto& entity : scene.getEntities()){
        if (getWorldBounds(*entity).has_value()){
            colliderCounter++;
        }
    }
    return colliderCounter;
}

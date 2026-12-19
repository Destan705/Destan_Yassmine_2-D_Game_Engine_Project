#include "example_behavior.h"
#include "entity.h"
#include "transform_component.h"
#include "input.h"
#include "logger.h"

void ExampleMove::start() {
    logMessage(logger_level::Info, "ExampleMove started");
}

void ExampleMove::update(float dt) {
    Entity* entity = getOwner();
    if (entity == nullptr) {
        return;
    }

    auto* transform = entity->getComponent<TransformComponent>();
    if (transform == nullptr) {
        return;
    }

    // Multiply by delta time so movement is independent of frame rate
    if (isKeyHeld(Key::Right)) {
        transform->x += 100.0f * dt;
    }
    if (isKeyHeld(Key::Left)) {
        transform->x -= 100.0f * dt;
    }
}

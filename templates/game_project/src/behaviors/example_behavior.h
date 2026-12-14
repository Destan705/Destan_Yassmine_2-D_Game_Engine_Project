#pragma once

#include "behavior.h"

// Example behavior that moves an entity horizontally with the arrow keys
class ExampleMove : public Behavior {
public:
    void start() override;
    void update(float dt) override;
};

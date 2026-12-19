#pragma once
#include "component.h"
#include "rendertypes.h"
#include <vector>

class AnimationComponent : public Component {

  private:
    std::vector<Bounds> frames; // Source rectangles in texture pixels.
    float duration = 0.0f; // Seconds per frame.
    bool repeat = true;
    std::size_t currentFrame = 0;
    float elapsed = 0.0f;
    bool paused = false;

  public:
    AnimationComponent(const std::vector<Bounds>& newFrames, float newDuration, bool newRepeat);
    void update(float dt) override;
    void pause();
    void resume();
    void restart();
    const std::vector<Bounds>& getFrames() const;
    float getDuration() const;
    bool getRepeat() const;

    void setConfiguration(const std::vector<Bounds>& newFrames, float newDuration, bool newRepeat);
};

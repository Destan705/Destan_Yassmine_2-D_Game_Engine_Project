#pragma once
#include "event_dispatcher.h"
#include "scene.h"
#include <memory>

class SceneManager {

  public:
    explicit SceneManager(EventDispatcher& dispatcher);

    void setActiveScene(std::unique_ptr<Scene> scene);

    // Makes `scene` active and hands the previous scene back instead of
    // destroying it (Play mode keeps the edited scene aside this way).
    // Dispatches the same scene-change event. Throws if `scene` is null.
    std::unique_ptr<Scene> swapActiveScene(std::unique_ptr<Scene> scene);

    Scene& getActiveScene();

    void update(float dt);

  private:
    std::unique_ptr<Scene> currentScene;

    EventDispatcher& eventDispatcher;
};
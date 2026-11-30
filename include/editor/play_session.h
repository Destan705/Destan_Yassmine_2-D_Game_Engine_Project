#pragma once

#include "asset_manager.h"
#include "editor_state.h"
#include "scene.h"
#include "scene_manager.h"
#include "scene_serializer.h"

#include <cstdint>
#include <memory>
#include <optional>

// What sync() did this frame.
enum class PlaySessionChange {
    None,    // nothing to do
    Started, // Play pressed: a runtime copy is now the active scene
    Stopped, // Stop pressed: the edited scene is active again
    Failed   // the runtime copy could not be made; still editing the original
};

// Keeps Play mode from touching the scene the user is editing.
//
// Play:  the edited scene is copied in memory (no temporary files), the copy
//        becomes the active scene, and the original is kept aside untouched.
// Pause: nothing to do here; the engine simply stops updating the copy.
// Stop:  the copy is destroyed and the original comes back exactly as it was,
//        with the same selection and the same unsaved-changes flag.
//
// EditorState holds what the user asked for (Edit / Playing / Paused) and
// sync() makes the scenes match it. The engine calls sync() once per frame at
// a safe point, when nothing is looping over entities.
class PlaySession {
  public:
    PlaySessionChange sync(SceneManager& sceneManager, SceneSerializer& serializer,
                           AssetManager& assetManager, EditorState& editorState);

    // True while a runtime copy is active and the edited scene is kept aside.
    bool isRunning() const;

    // The edited scene while Play is running, or nullptr in Edit mode.
    const Scene* getEditedScene() const;

  private:
    PlaySessionChange start(SceneManager& sceneManager, SceneSerializer& serializer,
                            AssetManager& assetManager, EditorState& editorState);
    PlaySessionChange stop(SceneManager& sceneManager, EditorState& editorState);

    std::unique_ptr<Scene> editedScene; // kept aside, untouched, during Play
    std::optional<std::uint64_t> savedSelection;
    bool savedDirty = false;
};

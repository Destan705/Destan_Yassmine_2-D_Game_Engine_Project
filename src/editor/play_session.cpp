#include "play_session.h"
#include "logger.h"

#include <exception>
#include <string>
#include <utility>

namespace {
// The copy keeps entity order but not entity IDs, so match by position.
std::optional<std::uint64_t> matchingEntityId(const Scene& from, const Scene& to,
                                              std::uint64_t id) {
    const auto& fromEntities = from.getEntities();
    const auto& toEntities = to.getEntities();
    for (std::size_t i = 0; i < fromEntities.size() && i < toEntities.size(); ++i) {
        if (fromEntities[i]->getId() == id) {
            return toEntities[i]->getId();
        }
    }
    return std::nullopt;
}
} // namespace

PlaySessionChange PlaySession::sync(SceneManager& sceneManager, SceneSerializer& serializer,
                                    AssetManager& assetManager, EditorState& editorState) {
    const bool wantRuntime = editorState.isRuntimeActive();
    if (wantRuntime && !isRunning()) {
        return start(sceneManager, serializer, assetManager, editorState);
    }
    if (!wantRuntime && isRunning()) {
        return stop(sceneManager, editorState);
    }
    return PlaySessionChange::None;
}

bool PlaySession::isRunning() const { return editedScene != nullptr; }

const Scene* PlaySession::getEditedScene() const { return editedScene.get(); }

PlaySessionChange PlaySession::start(SceneManager& sceneManager, SceneSerializer& serializer,
                                     AssetManager& assetManager, EditorState& editorState) {
    const Scene& edited = sceneManager.getActiveScene();

    // 1. Copy first. If it fails, nothing has changed and we stay in Edit.
    std::unique_ptr<Scene> runtime;
    try {
        runtime = serializer.copy(edited, assetManager);
    } catch (const std::exception& e) {
        editorState.stop();
        logMessage(logger_level::Error, std::string("Could not start Play: ") + e.what());
        return PlaySessionChange::Failed;
    }

    // 2. Remember the editor state that Stop must give back.
    savedSelection = editorState.getSelectedId();
    savedDirty = editorState.isDirty();

    std::optional<std::uint64_t> runtimeSelection;
    if (savedSelection.has_value()) {
        runtimeSelection = matchingEntityId(edited, *runtime, *savedSelection);
    }

    // 3. Run the copy; keep the original aside.
    editedScene = sceneManager.swapActiveScene(std::move(runtime));

    editorState.onSceneReplaced(); // clears selection, collisions, pending delete
    if (runtimeSelection.has_value()) {
        editorState.select(*runtimeSelection); // keep the same entity selected
    }

    logMessage(logger_level::Info, "Play started");
    return PlaySessionChange::Started;
}

PlaySessionChange PlaySession::stop(SceneManager& sceneManager, EditorState& editorState) {
    // Put the original back. The runtime copy is destroyed here, which also
    // runs cleanup() on its behaviors.
    std::unique_ptr<Scene> runtime = sceneManager.swapActiveScene(std::move(editedScene));
    runtime.reset();

    editorState.onSceneReplaced();
    if (savedSelection.has_value()) {
        editorState.select(*savedSelection);
    }
    if (savedDirty) {
        editorState.markDirty();
    } else {
        editorState.clearDirty();
    }
    savedSelection.reset();

    logMessage(logger_level::Info, "Play stopped");
    return PlaySessionChange::Stopped;
}

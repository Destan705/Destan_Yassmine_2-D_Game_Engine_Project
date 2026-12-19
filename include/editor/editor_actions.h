#pragma once
#include "entity.h"
#include "scene.h"
#include "editor_state.h"
#include <string>
#include <filesystem>
#include <map>
#include <string>

class BehaviorRegistry;

class AssetManager;
class SceneManager;
class SceneSerializer;
class EditorState;

enum class EditResult{

Applied,
NoChange,
Rejected

};

enum class UnsavedChangesChoice{
    Save,
    Discard,
    Cancel
};

enum class SceneRequestStatus{
    Opened,
    AwaitingConfirmation,
    ReadyToClose,
    ReadyToBuild,
    Rejected,
    Cancelled,
    Saved,
    AwaitingOverwrite,
    AwaitingSavePath
};

struct SceneFileResult{
    bool success;
    std::string message;
};

struct SceneRequestResult{
    SceneRequestStatus status;
    std::string message;
};

EditResult applyTransformEdit(Entity& entity, float x, float y, float width, float height);
std::uint64_t createEntityAction(Scene& scene, EditorState& editorState);

EditResult renameEntityAction(Entity& entity, const std::string& newName, EditorState& editorState);

EditResult applyColliderEdit(Entity& entity, float offsetX, float offsetY, float width, float height, bool enabled);

EditResult applySpriteEdit(Entity& entity, AssetManager& assetManager, const std::string& relativePath);

SceneFileResult openScene(SceneManager& sceneManager, SceneSerializer& sceneSerializer, AssetManager& assetManager, EditorState& editorState, const std::filesystem::path& assetRoot, const std::string& relativePath);

SceneFileResult saveSceneAs(SceneManager& sceneManager, SceneSerializer& sceneSerializer, const AssetManager& assetManager, EditorState& editorState, const std::filesystem::path& assetRoot, const std::string& relativePath);

SceneFileResult saveScene(SceneManager& sceneManager, SceneSerializer& sceneSerializer, const AssetManager& assetManager, EditorState& editorState, const std::filesystem::path& assetRoot);

SceneRequestResult requestNewScene(SceneManager& manager, SceneSerializer& serializer,
    AssetManager& assets, EditorState& state, const std::filesystem::path& root, std::string name);

SceneRequestResult resolveOverwrite(SceneManager& manager, SceneSerializer& serializer,
    AssetManager& assets, EditorState& state, const std::filesystem::path& root, bool replace);

SceneFileResult duplicateEntityAction(Scene& scene, EditorState& state, const BehaviorRegistry& registry);

SceneRequestResult requestOpen(SceneManager& sceneManager, SceneSerializer& sceneSerializer, AssetManager& assetManager, EditorState& editorState, const std::filesystem::path& assetRoot, const std::string& relativePath);

SceneRequestResult requestClose(EditorState& editorState);
SceneRequestResult requestBuild(EditorState& editorState);

SceneRequestResult executePendingAction(SceneManager& sceneManager, SceneSerializer& sceneSerializer, AssetManager& assetManager, EditorState& editorState, const std::filesystem::path& assetRoot);

SceneRequestResult resolveUnsavedChanges(SceneManager& sceneManager, SceneSerializer& sceneSerializer, AssetManager& assetManager, EditorState& editorState, const std::filesystem::path& assetRoot, UnsavedChangesChoice choice);

SceneRequestResult provideSavePath(SceneManager& sceneManager, SceneSerializer& sceneSerializer, AssetManager& assetManager, EditorState& editorState, const std::filesystem::path& assetRoot, const std::string& relativePath);

EditResult addBehaviorAction(Entity& entity, const BehaviorRegistry& registry, const std::string& name, EditorState& editorState, std::string& feedback);

EditResult removeBehaviorAction(Entity& entity, const std::string& name, EditorState& editorState, std::string& feedback);

EditResult applyBehaviorParameters(Entity& entity, const std::string& name, const std::map<std::string, float>& params, EditorState& editorState, std::string& feedback);
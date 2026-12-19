#pragma once

#include <optional>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "editor_state.h"
#include "scene.h"
#include "asset_manager.h"
#include "rendertypes.h"

class BehaviorRegistry;

class InspectorPanel {
private:
    float editX = 0.0f;
    float editY = 0.0f;
    float editHeight = 0.0f;
    float editWidth = 0.0f;

    float editColliderOffsetX = 0.0f;
    float editColliderOffsetY = 0.0f;
    float editColliderWidth = 0.0f;
    float editColliderHeight = 0.0f;
    bool editColliderEnabled = true;

    char editSpritePath[1024] = "";
    std::string spriteEditFeedback;
    std::string colliderAddFeedback;

    // Keep parameter edits separate from live behavior values until Apply.
    std::string selectedBehaviorName;
    std::map<std::string, std::map<std::string, float>> behaviorDrafts;
    std::string behaviorFeedback;

    // Animation drafts. The form is open only while a draft texture is set.
    bool animationDraftEditsExisting = false;
    std::optional<textureHandle> animationDraftTexture;
    std::vector<Bounds> animationFrames;
    float animationFrameDuration = 0.25f;
    bool animationLoop = true;
    std::string animationFeedback;

    std::optional<std::uint64_t> lastSelectedId;
    std::uint64_t lastSceneGeneration = 0;
    bool lastPaused = true;

    void drawBehaviors(Entity& entity, EditorState& editorState, const BehaviorRegistry& behaviorRegistry);
    void resetAnimationDraft();
    bool drawAnimation(Entity& entity, EditorState& editorState, AssetManager& assetManager);

public:
    void draw(EditorState& editorState, Scene& scene, AssetManager& assetManager, const BehaviorRegistry& behaviorRegistry);
};

#pragma once 
#include <optional>
#include <cstdint>
#include "editor_state.h"
#include "scene.h"
#include "asset_manager.h"
#include <string>
#include <map>

class BehaviorRegistry;



class InspectorPanel{

    private:

        float editX = 0.0f;

        float editY = 0.0f;

        float editHeight=0.0f;

        float editWidth = 0.0f;

        float editColliderOffsetX = 0.0f;

        float editColliderOffsetY = 0.0f;

        float editColliderWidth = 0.0f;

        float editColliderHeight = 0.0f;

        bool editColliderEnabled = true;

        char editSpritePath[1024] = "";

        std::string spriteEditFeedback = "";

        std::string colliderAddFeedback = "";

        std::optional<std::uint64_t> lastSelectedId;

        std::uint64_t lastSceneGeneration = 0;

        bool lastPaused = true;

        std::string selectedBehaviorName;

        std::map<std::string, std::map<std::string, float>> behaviorDrafts;

        std::string behaviorFeedback;

        void drawBehaviors(Entity& entity, EditorState& editorState, const BehaviorRegistry& behaviorRegistry);

    public:

        void draw(EditorState& editorState, Scene& scene, AssetManager& assetManager, const BehaviorRegistry& behaviorRegistry);
};
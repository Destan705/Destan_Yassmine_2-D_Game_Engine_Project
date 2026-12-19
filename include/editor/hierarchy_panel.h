#pragma once

#include <optional>
#include <string>
#include <cstdint>

class EditorState;
class BehaviorRegistry;
class Scene;

class HierarchyPanel {
    public:
        void draw(EditorState& editorState, Scene* activeScene, const BehaviorRegistry& registry, std::string& feedback);
    private:
    std::uint64_t lastSceneGeneration = 0;
    char renameBuffer[128] = "";
    std::optional<std::uint64_t> renameTargetId;   // which entity the buffer was filled for
};
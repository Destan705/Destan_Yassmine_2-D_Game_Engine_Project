
#include "inspector_panel.h"
#include "editor_layout.h"
#include "transform_component.h"
#include "imgui.h"
#include "editor_actions.h"
#include "editor_theme.h"
#include "collider_component.h"
#include "animation_component.h"
#include "sprite_component.h"
#include "behavior_registry.h"
#include "behavior_component.h"
#include <algorithm>
#include <vector>
#include <stdexcept>
#include <cstdio>
#include <exception>
#include <cmath>
#include <cstddef>
#include <cfloat>



// PHASE4_WIDGET_POLISH_V1: consistent full-width property fields.
namespace {
void propertyFloat(const char* caption, const char* id, float* value) {
    ImGui::TextDisabled("%s", caption);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputFloat(id, value);
}

// Pair X/Y and width/height without changing input IDs or draft values.
void propertyPair(const char* left, const char* leftId, float* a, const char* right, const char* rightId, float* b) {
    const float width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (width < 5.0f * ImGui::GetFontSize()) {
        propertyFloat(left, leftId, a);
        propertyFloat(right, rightId, b);
        return;
    }
    const float column = ImGui::GetCursorPosX() + width + ImGui::GetStyle().ItemSpacing.x;
    ImGui::TextDisabled("%s", left);
    ImGui::SameLine(column);
    ImGui::TextDisabled("%s", right);
    ImGui::SetNextItemWidth(width);
    ImGui::InputFloat(leftId, a);
    ImGui::SameLine(column);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputFloat(rightId, b);
}

void propertyText(const char* caption, const char* id, char* value, std::size_t capacity) {
    ImGui::TextDisabled("%s", caption);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputText(id, value, capacity);
}
}

// Draws the Inspector window for the selected entity.
// Call once per frame between beginFrame() and render().
// scene: where the selected entity is looked up and edited.
// editorState: selection, pause state, and dirty flag.
// assetManager: retrieves current texture paths and loads replacement textures.

void InspectorPanel::draw(EditorState& editorState, Scene& scene, AssetManager& assetManager, const BehaviorRegistry& behaviorRegistry){

    if (ImGui::Begin("Inspector", nullptr, EditorLayout::panelFlags)) {
        if (editorState.getSelectedId() == std::nullopt) {
            ImGui::Spacing();
            ImGui::TextWrapped("Select an entity to edit its properties.");
            lastSelectedId.reset();
            resetAnimationDraft();

        } else {
            std::uint64_t id = editorState.getSelectedId().value();
            Entity* selected = nullptr;

            for (auto& entity : scene.getEntities()) {
                if (entity->getId() == id) {
                    selected = entity.get();
                    break;
                }
            }

            if (selected == nullptr) {
                ImGui::Spacing();
                ImGui::TextWrapped("Select an entity to edit its properties.");
                lastSelectedId.reset();
                resetAnimationDraft();

            } else {
                ImGui::PushTextWrapPos(0.0f);
                EditorTheme::heading(selected->getName().c_str(), 19.0f);
                ImGui::PopTextWrapPos();
                const std::string idLabel = "ID " + std::to_string(id);
                const float idX = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x -
                                  ImGui::CalcTextSize(idLabel.c_str()).x;
                if (idX > ImGui::GetCursorPosX() + ImGui::GetItemRectSize().x + ImGui::GetStyle().ItemSpacing.x) {
                    ImGui::SameLine(idX);
                }
                ImGui::TextDisabled("%s", idLabel.c_str());

                TransformComponent* transformComponent = selected->getComponent<TransformComponent>();
                ColliderComponent* colliderComponent = selected->getComponent<ColliderComponent>();
                SpriteComponent* spriteComponent = selected->getComponent<SpriteComponent>();
                AnimationComponent* animationComponent = selected->getComponent<AnimationComponent>();


                enum class ComponentRemoval {
                    None,
                    Sprite,
                    Collider,
                    Animation
                };

                ComponentRemoval removalRequested = ComponentRemoval::None;


                bool pausedNow = editorState.getPause();
                bool justPaused = pausedNow && !lastPaused;

                // Refresh editable values when the selection or scene changes,
                // when the game transitions from running to paused, and every
                // frame while Playing (the fields are read-only then and show
                // the live runtime values).
                if (editorState.getSceneGeneration() != lastSceneGeneration
                    || editorState.getSelectedId() != lastSelectedId
                    || justPaused
                    || editorState.isSimulating()) {

                    if (transformComponent != nullptr) {
                        editX = transformComponent->x;
                        editY = transformComponent->y;
                        editWidth = transformComponent->width;
                        editHeight = transformComponent->height;
                    }

                    if (colliderComponent != nullptr) {
                        editColliderOffsetX = colliderComponent->getOffsetX();
                        editColliderOffsetY = colliderComponent->getOffsetY();
                        editColliderWidth = colliderComponent->getWidth();
                        editColliderHeight = colliderComponent->getHeight();
                        editColliderEnabled = colliderComponent->isEnabled();
                    }

                    spriteEditFeedback.clear();
                    colliderAddFeedback.clear();
                    selectedBehaviorName.clear();
                    behaviorDrafts.clear();
                    behaviorFeedback.clear();
                    resetAnimationDraft();

                    if (spriteComponent != nullptr) {
                        try {
                            int editSpritePathResult = std::snprintf(
                                editSpritePath,
                                sizeof(editSpritePath),
                                "%s",
                                assetManager.getPath(spriteComponent->getTexture()).c_str()
                            );

                            if (editSpritePathResult < 0
                                || editSpritePathResult >= static_cast<int>(sizeof(editSpritePath))) {

                                editSpritePath[0] = '\0';
                                spriteEditFeedback = "Unable to copy current texture path.";
                            }

                        } catch (const std::exception&) {
                            editSpritePath[0] = '\0';
                            spriteEditFeedback = "Unable to retrieve current texture path.";
                        }

                    } else {
                        editSpritePath[0] = '\0';
                    }

                    lastSceneGeneration = editorState.getSceneGeneration();
                    lastSelectedId = editorState.getSelectedId();
                }

                lastPaused = pausedNow;

                // -------------------- Transform --------------------

                EditorTheme::section("Transform");

                if (transformComponent != nullptr) {
                    ImGui::BeginDisabled(!editorState.isEditMode());

                    propertyPair("X", "##TransformX", &editX, "Y", "##TransformY", &editY);
                    propertyPair("Width", "##TransformWidth", &editWidth, "Height", "##TransformHeight", &editHeight);

                    bool frame = ImGui::Button("Apply##Transform");

                    ImGui::EndDisabled();

                    if (frame) {
                        EditResult editResult = applyTransformEdit(
                            *selected,
                            editX,
                            editY,
                            editWidth,
                            editHeight
                        );

                        if (editResult == EditResult::Applied) {
                            editorState.markDirty();
                        }
                    }

                } else {
                    ImGui::Text("No Transform Component");
                }

                // -------------------- Collider --------------------

                EditorTheme::section("Collider");

                if (colliderComponent != nullptr) {
                    ImGui::BeginDisabled(!editorState.isEditMode());

                    propertyPair("Offset X", "##ColliderOffsetX", &editColliderOffsetX, "Offset Y", "##ColliderOffsetY", &editColliderOffsetY);
                    propertyPair("Width", "##ColliderWidth", &editColliderWidth, "Height", "##ColliderHeight", &editColliderHeight);
                    ImGui::Checkbox("Enabled", &editColliderEnabled);

                    bool frame = ImGui::Button("Apply##Collider");

                    ImGui::EndDisabled();

                    if (frame) {
                        EditResult editResult = applyColliderEdit(
                            *selected,
                            editColliderOffsetX,
                            editColliderOffsetY,
                            editColliderWidth,
                            editColliderHeight,
                            editColliderEnabled
                        );

                        if (editResult == EditResult::Applied) {
                            editorState.markDirty();
                        }
                    }

                    ImGui::BeginDisabled(!editorState.isEditMode());

                    if (ImGui::Button("Remove Collider")) {
                        removalRequested = ComponentRemoval::Collider;
                    }

                    ImGui::EndDisabled();

                } else {

                    ImGui::BeginDisabled(!editorState.isEditMode());

                    if (ImGui::Button("Add Collider")) {
                        // Use Transform dimensions when valid.
                        // Otherwise, use 32x32.
                        float width = transformComponent != nullptr &&  std::isfinite(transformComponent->width) && transformComponent->width > 0.0f
                                ? transformComponent->width
                                : 32.0f;

                        float height = transformComponent != nullptr && std::isfinite(transformComponent->height) && transformComponent->height > 0.0f
                                ? transformComponent->height
                                : 32.0f;

                        try {
                            selected->addComponent<ColliderComponent>(
                                0.0f, 0.0f, width, height, true
                            );

                            // Prepare the Inspector fields for the next frame.
                            editColliderOffsetX = 0.0f;
                            editColliderOffsetY = 0.0f;
                            editColliderWidth = width;
                            editColliderHeight = height;
                            editColliderEnabled = true;

                            editorState.markDirty();
                            colliderAddFeedback.clear();

                        } catch (const std::exception& e) {
                            colliderAddFeedback =
                                std::string("Could not add Collider: ") + e.what();
                        }
                    }

                    ImGui::EndDisabled();

                    if (!colliderAddFeedback.empty()) {
                        ImGui::TextWrapped("%s", colliderAddFeedback.c_str());
                    }
                }

                // -------------------- Sprite --------------------

                EditorTheme::section("Sprite");

                if (spriteComponent != nullptr) {

                    // Keep the applied texture visible while editing a different path.
                    try {
                        const auto& current = assetManager.getPath(spriteComponent->getTexture());
                        if (current != editSpritePath) {
                            ImGui::TextWrapped("Current texture: %s", current.c_str());
                        }
                    } catch (const std::out_of_range&) {
                        ImGui::TextDisabled("Current texture unknown");
                    }

                    // Editable texture path.
                    ImGui::BeginDisabled(!editorState.isEditMode());

                    propertyText("Texture path", "##EditSpritePath", editSpritePath, sizeof(editSpritePath));

                    bool frame = ImGui::Button("Apply##Sprite");

                    ImGui::EndDisabled();

                    if (frame) {
                        EditResult editResult = applySpriteEdit(
                            *selected,
                            assetManager,
                            editSpritePath
                        );

                        switch (editResult) {
                            case EditResult::Applied:
                                editorState.markDirty();
                                spriteEditFeedback = "Texture updated successfully.";
                                break;

                            case EditResult::NoChange:
                                spriteEditFeedback = "No changes made.";
                                break;

                            case EditResult::Rejected:
                                spriteEditFeedback = "Invalid path or incompatible texture.";
                                break;
                        }
                    }

                    // Keep displaying feedback after the Apply button is clicked.
                    if (!spriteEditFeedback.empty()) {
                        ImGui::TextWrapped("%s", spriteEditFeedback.c_str());
                    }


                    ImGui::BeginDisabled(!editorState.isEditMode());

                    if (ImGui::Button("Remove Sprite")) {
                        if (animationComponent != nullptr) {
                            spriteEditFeedback = "Remove Animation before removing Sprite.";
                        } else {
                            removalRequested = ComponentRemoval::Sprite;
                        }
                    }

                    ImGui::EndDisabled();

         
                } else {

                    ImGui::BeginDisabled(!editorState.isEditMode());

                    ImGui::TextDisabled("Texture path");
                    ImGui::SetNextItemWidth(-FLT_MIN);
                    ImGui::InputTextWithHint("##AddSpritePath", "textures/player.png", editSpritePath, sizeof(editSpritePath));

                    if (ImGui::Button("Add Sprite")) {
                        try {
                            // Load an existing texture or retrieve its cached handle
                            textureHandle handle = assetManager.loadTexture(std::string(editSpritePath));

                            // Attach the component to the selected entity
                            selected->addComponent<SpriteComponent>(handle);

                            editorState.markDirty();
                            spriteEditFeedback = "Sprite added successfully.";

                        } catch (const std::exception& e) {
                            spriteEditFeedback =
                                std::string("Could not add Sprite: ") + e.what();
                        }
                    }

                    ImGui::EndDisabled();

                    if (!spriteEditFeedback.empty()) {
                        ImGui::TextWrapped("%s", spriteEditFeedback.c_str());
                    }
                }
                
                // -------------------- Animation --------------------

                if (drawAnimation(*selected, editorState, assetManager)) {
                    removalRequested = ComponentRemoval::Animation;
                }

                // -------------------- Behaviors --------------------
                
                drawBehaviors(*selected, editorState, behaviorRegistry);


                if (editorState.isEditMode()) {
                    bool removed = false;

                    switch (removalRequested) {
                        case ComponentRemoval::Collider:
                            removed = selected->removeComponent<ColliderComponent>();
                            break;

                        case ComponentRemoval::Sprite:
                            if (selected->getComponent<AnimationComponent>() == nullptr) {
                                removed = selected->removeComponent<SpriteComponent>();
                            }
                            break;

                        case ComponentRemoval::Animation:
                            removed = selected->removeComponent<AnimationComponent>();
                            if (removed) {
                                // Restore normal full-texture rendering only after removal succeeds.
                                auto* sprite = selected->getComponent<SpriteComponent>();
                                if (sprite != nullptr) {
                                    sprite->sourceSet(std::nullopt);
                                }
                                resetAnimationDraft();
                                animationFeedback = "Animation removed successfully.";
                            }
                            break;

                        case ComponentRemoval::None:
                            break;
                    }

                    if (removed) {
                        editorState.markDirty();
                    }
                }

            }
        }
    }

    ImGui::End();
}

void InspectorPanel::resetAnimationDraft() {
    animationDraftTexture.reset();
    animationDraftEditsExisting = false;
    animationFrames.clear();
    animationFrameDuration = 0.25f;
    animationLoop = true;
    animationFeedback.clear();
}

// Returns true when the existing animation should be removed at the safe boundary.
bool InspectorPanel::drawAnimation(Entity& entity, EditorState& editorState, AssetManager& assetManager) {
    EditorTheme::section("Animation");

    auto* animation = entity.getComponent<AnimationComponent>();
    auto* sprite = entity.getComponent<SpriteComponent>();
    const bool canEdit = editorState.isEditMode();

    // Cancel a draft if the target changes or editing is no longer allowed.
    if (animationDraftTexture.has_value() && (!canEdit || sprite == nullptr || *animationDraftTexture != sprite->getTexture() || animationDraftEditsExisting != (animation != nullptr))) {
        resetAnimationDraft();
    }

    if (animation != nullptr) {
        ImGui::Text("Frames: %zu", animation->getFrames().size());
        ImGui::TextWrapped("Duration: %.3f s per frame", animation->getDuration());
        ImGui::Text("Repeat: %s", animation->getRepeat() ? "Yes" : "No");
    }

    if (sprite == nullptr) {
        ImGui::TextWrapped("Add a sprite to enable animation.");
    }

    bool openRequested = false;
    bool removeRequested = false;
    if (!animationDraftTexture.has_value()) {
        ImGui::BeginDisabled(!canEdit || sprite == nullptr);
        openRequested = ImGui::Button(animation != nullptr ? "Edit Animation" : "Add Animation");
        ImGui::EndDisabled();

        if (animation != nullptr) {
            if (ImGui::GetContentRegionAvail().x > ImGui::CalcTextSize("Edit AnimationRemove Animation").x +
                ImGui::GetStyle().FramePadding.x * 4 + ImGui::GetStyle().ItemSpacing.x) {
                ImGui::SameLine();
            }
            ImGui::BeginDisabled(!canEdit);
            removeRequested = ImGui::Button("Remove Animation");
            ImGui::EndDisabled();
        }

        if (!openRequested) {
            if (!animationFeedback.empty()) {
                ImGui::TextWrapped("%s", animationFeedback.c_str());
            }
            return removeRequested;
        }
    }

    // The form uses source rectangles in texture pixels, not world bounds.
    const textureHandle texture = sprite->getTexture();
    int textureWidth = 0;
    int textureHeight = 0;
    try {
        const auto dimensions = assetManager.getOriginalDimensions(texture);
        textureWidth = dimensions.first;
        textureHeight = dimensions.second;
        if (textureWidth <= 0 || textureHeight <= 0) {
            throw std::runtime_error("Invalid sprite texture dimensions.");
        }

        if (openRequested) {
            resetAnimationDraft();
            if (animation != nullptr) {
                animationFrames = animation->getFrames();
                animationFrameDuration = animation->getDuration();
                animationLoop = animation->getRepeat();
            } else {
                animationFrames = {{0.0f, 0.0f, static_cast<float>(textureWidth), static_cast<float>(textureHeight)}};
            }
            animationDraftEditsExisting = animation != nullptr;
            animationDraftTexture = texture;
        }
    } catch (const std::exception& e) {
        resetAnimationDraft();
        animationFeedback = std::string("Cannot configure Animation: ") + e.what();
        ImGui::TextWrapped("%s", animationFeedback.c_str());
        return false;
    }

    ImGui::PushID("AnimationDraft");
    ImGui::TextUnformatted(animationDraftEditsExisting ? "Edit Animation" : "New Animation");
    ImGui::TextDisabled("Sprite sheet: %d x %d px", textureWidth, textureHeight);
    ImGui::TextWrapped("Define source rectangles in texture pixels, in playback order.");
    propertyFloat("Seconds per frame", "##Duration", &animationFrameDuration);
    ImGui::Checkbox("Loop", &animationLoop);

    // Editing the draft does not modify the entity or mark the scene dirty.
    std::optional<std::size_t> frameToRemove;
    for (std::size_t i = 0; i < animationFrames.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        const ImGuiTreeNodeFlags flags = i == 0 ? ImGuiTreeNodeFlags_DefaultOpen : 0;
        if (ImGui::TreeNodeEx("##Frame", flags, "Frame %zu", i + 1)) {
            Bounds& frame = animationFrames[i];
            propertyPair("X", "##X", &frame.x, "Y", "##Y", &frame.y);
            propertyPair("Width", "##Width", &frame.w, "Height", "##Height", &frame.h);

            ImGui::BeginDisabled(animationFrames.size() <= 1);
            if (ImGui::Button("Remove Frame")) {
                frameToRemove = i;
            }
            ImGui::EndDisabled();
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    if (frameToRemove.has_value()) {
        animationFrames.erase(animationFrames.begin() + static_cast<std::ptrdiff_t>(*frameToRemove));
    }

    if (ImGui::Button("Add Frame")) {
        // Start from the previous frame; advance horizontally if it fits.
        Bounds next = animationFrames.back();
        if (std::isfinite(next.x) && std::isfinite(next.w) && next.x >= 0.0f && next.w > 0.0f && static_cast<double>(next.x) + 2.0 * next.w <= textureWidth) {
            next.x += next.w;
        }
        animationFrames.push_back(next);
    }

    if (ImGui::Button(animationDraftEditsExisting ? "Apply Changes" : "Create Animation")) {
        try {
            if (!editorState.isEditMode()) {
                throw std::runtime_error("Animation can only be configured in Edit mode.");
            }
            if (animationFrames.empty() || !std::isfinite(animationFrameDuration) || animationFrameDuration <= 0.0f) {
                throw std::runtime_error("Provide at least one frame and a finite, positive frame duration.");
            }

            for (std::size_t i = 0; i < animationFrames.size(); ++i) {
                const Bounds& frame = animationFrames[i];
                const bool finite = std::isfinite(frame.x) && std::isfinite(frame.y) && std::isfinite(frame.w) && std::isfinite(frame.h);
                const bool positive = frame.x >= 0.0f && frame.y >= 0.0f && frame.w > 0.0f && frame.h > 0.0f;
                const bool inside = static_cast<double>(frame.x) + frame.w <= textureWidth && static_cast<double>(frame.y) + frame.h <= textureHeight;
                if (!finite || !positive || !inside) {
                    throw std::runtime_error("Frame " + std::to_string(i + 1) + " must have positive dimensions and fit inside the sprite sheet.");
                }
            }

            bool changed = true;
            const bool editing = animationDraftEditsExisting;
            if (editing) {
                const auto& oldFrames = animation->getFrames();
                const bool sameFrames = std::equal(oldFrames.begin(), oldFrames.end(), animationFrames.begin(), animationFrames.end(), [](const Bounds& a, const Bounds& b) {
                    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
                });
                changed = !sameFrames || animation->getDuration() != animationFrameDuration || animation->getRepeat() != animationLoop;
                if (changed) {
                    animation->setConfiguration(animationFrames, animationFrameDuration, animationLoop);
                }
            } else {
                entity.addComponent<AnimationComponent>(animationFrames, animationFrameDuration, animationLoop);
            }

            if (changed) {
                // Preview frame 1 without advancing the simulation.
                sprite->sourceSet(animationFrames.front());
                editorState.markDirty();
            }
            resetAnimationDraft();
            animationFeedback = !changed ? "No changes made." : editing ? "Animation updated successfully." : "Animation added successfully.";
        } catch (const std::exception& e) {
            animationFeedback = std::string("Could not configure Animation: ") + e.what();
        }
    }

    // Cancel discards the draft, leaving the entity and dirty flag untouched.
    if (animationDraftTexture.has_value()) {
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) {
            resetAnimationDraft();
        }
    }

    if (!animationFeedback.empty()) {
        ImGui::TextWrapped("%s", animationFeedback.c_str());
    }
    ImGui::PopID();
    return false;
}

void InspectorPanel::drawBehaviors(Entity& entity, EditorState& editorState, const BehaviorRegistry& behaviorRegistry) {
    EditorTheme::section("Behaviors");

    auto* behaviorComponent = entity.getComponent<BehaviorComponent>();
    std::string removalRequested;

    // Display attached behaviors.
    if (behaviorComponent == nullptr || behaviorComponent->getBehaviorNames().empty()) {
        ImGui::TextDisabled("No behaviors attached");
    } else {
        const auto behaviorNames = behaviorComponent->getBehaviorNames();

        for (const auto& name : behaviorNames) {
            Behavior* behavior = behaviorComponent->getBehavior(name);

            if (behavior == nullptr) {
                continue;
            }

            ImGui::PushID(name.c_str());
            ImGui::TextUnformatted(name.c_str());

            ImGui::BeginDisabled(!editorState.isEditMode());

            // Initialize the draft if it does not already exist.
            if (!behaviorDrafts.contains(name)) {
                behaviorDrafts[name] = behavior->getParameters();
            }

            auto& params = behaviorDrafts.at(name);

            // Display configurable parameters.
            if (params.empty()) {
                ImGui::TextDisabled("No configurable parameters");
            } else {
                for (auto& [paramName, value] : params) {
                    ImGui::PushID(paramName.c_str());
                    propertyFloat(paramName.c_str(), "##BehaviorParameter", &value);
                    ImGui::PopID();
                }

                // Commit parameter changes.
                if (ImGui::Button("Apply")) {
                    EditResult result = applyBehaviorParameters(entity, name, params, editorState, behaviorFeedback);

                    if (result != EditResult::Rejected) {
                        params = behavior->getParameters();
                    }
                }
            }

            // Request removal after iteration.
            if (ImGui::Button("Remove")) {
                removalRequested = name;
            }

            ImGui::EndDisabled();
            ImGui::PopID();
            ImGui::Separator();
        }
    }

    // Remove the requested behavior safely after iteration.
    if (!removalRequested.empty()) {
        EditResult result = removeBehaviorAction(entity, removalRequested, editorState, behaviorFeedback);

        if (result == EditResult::Applied) {
            behaviorDrafts.erase(removalRequested);
        }
    }

    // Retrieve the component again because removal may have destroyed it.
    behaviorComponent = entity.getComponent<BehaviorComponent>();

    // Collect registered behaviors that are not already attached.
    std::vector<std::string> availableBehaviors;

    for (const auto& name : behaviorRegistry.getRegisteredNames()) {
        if (behaviorComponent == nullptr || behaviorComponent->getBehavior(name) == nullptr) {
            availableBehaviors.push_back(name);
        }
    }

    // Clear an invalid or outdated dropdown selection.
    if (std::find(availableBehaviors.begin(), availableBehaviors.end(), selectedBehaviorName) == availableBehaviors.end()) {
        selectedBehaviorName.clear();
    }

    ImGui::BeginDisabled(!editorState.isEditMode());

    // Display the Add Behavior dropdown.
    if (availableBehaviors.empty()) {
        ImGui::TextWrapped("No additional behaviors available");
    } else {
        const char* preview = selectedBehaviorName.empty() ? "Select behavior..." : selectedBehaviorName.c_str();

        if (ImGui::BeginCombo("##AvailableBehaviors", preview)) {
            for (const auto& name : availableBehaviors) {
                bool isSelected = selectedBehaviorName == name;

                if (ImGui::Selectable(name.c_str(), isSelected)) {
                    selectedBehaviorName = name;
                }

                if (isSelected) {
                    ImGui::SetItemDefaultFocus();
                }
            }

            ImGui::EndCombo();
        }

        // Add the selected behavior.
        ImGui::BeginDisabled(selectedBehaviorName.empty());

        if (ImGui::Button("Add Behavior")) {
            EditResult result = addBehaviorAction(entity, behaviorRegistry, selectedBehaviorName, editorState, behaviorFeedback);

            if (result == EditResult::Applied) {
                behaviorDrafts.erase(selectedBehaviorName);
                selectedBehaviorName.clear();
            }
        }

        ImGui::EndDisabled();
    }

    ImGui::EndDisabled();

    // Display feedback from editor actions.
    if (!behaviorFeedback.empty()) {
        ImGui::TextWrapped("%s", behaviorFeedback.c_str());
    }
}

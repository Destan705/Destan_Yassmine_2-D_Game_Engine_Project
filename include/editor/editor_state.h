#pragma once

#include <cstdint>
#include <optional>
#include <filesystem>
#include <vector>
#include <utility>

enum class PendingSceneAction {
    None,
    Create,
    Overwrite,
    Open,
    Close,
    Build
};

// What the editor is doing with the scene right now.
//   Edit    - the user edits the real scene. Nothing simulates.
//   Playing - a temporary runtime copy of the scene is simulating.
//   Paused  - the runtime copy exists but is frozen.
// Only Edit allows editing and file operations. Stop always returns to Edit
// and throws the runtime copy away (see PlaySession).
enum class SimulationState {
    Edit,
    Playing,
    Paused
};

// Shared editor information that every panel reads.
// Plain C++ (no ImGui), so it is easy to unit-test.
class EditorState {

public:
    // Entity selection.
    void select(std::uint64_t entityId);
    void unselect();
    std::optional<std::uint64_t> getSelectedId() const;

    // Scene replacement.
    void onSceneReplaced();
    std::uint64_t getSceneGeneration() const;

    // Simulation state (Edit / Playing / Paused).
    SimulationState getSimulationState() const;
    bool isEditMode() const;      // Edit: editing and Open/Save are allowed.
    bool isRuntimeActive() const; // Playing or Paused: a runtime copy is active.
    bool isSimulating() const;    // Playing: the runtime copy is updated each frame.

    void play();            // Edit or Paused -> Playing.
    void pause();           // Playing -> Paused. Does nothing otherwise.
    void resume();          // Paused -> Playing. From Edit it starts Play.
    void stop();            // Playing or Paused -> Edit (the runtime copy is discarded).
    void togglePlayPause(); // F1 / toolbar: Edit -> Playing -> Paused -> Playing.

    // True whenever the simulation is not running (Edit or Paused).
    // Kept for older callers; use isEditMode() to decide whether editing is allowed.
    bool getPause() const;

    // Dirty state.
    bool isDirty() const;
    void markDirty();
    void clearDirty();

    // Current scene file path.
    std::optional<std::filesystem::path> getCurrentScenePath() const;
    void setCurrentScenePath(std::filesystem::path path);
    void clearCurrentScenePath();

    // Pending scene file operations.
    PendingSceneAction getPendingAction() const;
    std::optional<std::filesystem::path> getPendingOpenPath() const;
    void setPendingCreate(const std::filesystem::path& path);
    void askOverwrite(const std::filesystem::path& path);
    const std::optional<std::filesystem::path>& getOverwritePath() const { return overwritePath; }
    void setPendingOpen(const std::filesystem::path& path);
    void setPendingClose();
    void setPendingBuild();
    void clearPendingAction();

    void setBuildAvailable(bool available) { buildAvailable = available; }
    bool isBuildAvailable() const { return buildAvailable; }

    // Save path popup state.
    bool isAwaitingSavePath() const;
    void setAwaitingSavePath(bool awaiting);


    void requestDelete(std::uint64_t id);

    std::optional<std::uint64_t> takePendingDelete();
    // Current collision snapshot.
    const std::vector<std::pair<std::uint64_t, std::uint64_t>>& getCollisions() const;
    void setCollisions(const std::vector<std::pair<std::uint64_t, std::uint64_t>>& collisionList);

    // Collider overlay visibility.
    bool getShowColliders() const;
    void setShowColliders(const bool displayColliders);

private:
    // Entity selection and scene generation.
    std::optional<std::uint64_t> selectId;
    std::uint64_t sceneGeneration = 0;

    // Simulation and dirty state.
    SimulationState simulationState = SimulationState::Edit;
    bool dirty = false;
    bool buildAvailable = false;

    std::optional<std::uint64_t> pendingDeleteId;
    
    // Scene file management.
    std::optional<std::filesystem::path> currentScenePath = std::nullopt;
    PendingSceneAction pendingAction = PendingSceneAction::None;
    std::optional<std::filesystem::path> overwritePath;
    // Destination of either Open or Create, retained through the unsaved prompt.
    std::optional<std::filesystem::path> pendingOpenPath = std::nullopt;
    bool awaitingSavePath = false;

    // Collider overlay state.
    std::vector<std::pair<std::uint64_t, std::uint64_t>> collisions;
    bool showColliders = true;
};
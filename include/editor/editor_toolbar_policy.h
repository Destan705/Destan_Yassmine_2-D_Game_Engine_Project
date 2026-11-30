#pragma once

#include "editor_state.h"

// Keep the toolbar and File menu consistent with the existing scene-file
// transaction rules. This header has no ImGui dependency and is unit-testable.
namespace EditorToolbarPolicy {
// Open / Save / Save As: only in Edit mode, never while a game copy is
// running or paused (that would save or replace the wrong scene).
inline bool canUseSceneFiles(const EditorState& state, bool dialogOpen) {
    return state.isEditMode() &&
           state.getPendingAction() == PendingSceneAction::None &&
           !dialogOpen;
}

// Play / Pause / Resume (also F1).
inline bool canTogglePlayback(const EditorState& state, bool dialogOpen) {
    return state.getPendingAction() == PendingSceneAction::None && !dialogOpen;
}

// Stop: only when a runtime copy exists (Playing or Paused).
inline bool canStop(const EditorState& state, bool dialogOpen) {
    return state.isRuntimeActive() && canTogglePlayback(state, dialogOpen);
}
} // namespace EditorToolbarPolicy

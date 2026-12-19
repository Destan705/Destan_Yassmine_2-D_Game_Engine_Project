#pragma once
#include <string>
#include <cstdint>

class EditorState;

enum class SceneFileCommandType{
    None,
    Create,
    Replace,
    CancelReplace,
    Open,
    Save,
    SaveAs,
    Build,
    ConfirmSave,
    ConfirmDiscard,
    ConfirmCancel,
    ProvideSavePath
};

struct SceneFileCommand{
    SceneFileCommandType type = SceneFileCommandType::None;
    std::string path;
};

class SceneFilePanel{

    private:
        char pathBuffer[1024] = {};
        std::string feedbackMessage = "";

        char savePathBuffer[1024] = {};
        bool standaloneSaveRequested = false;
        bool openDialogRequested = false;
        bool creatingScene = false;

        std::uint64_t lastSceneGeneration = 0;

        void drawOverwritePopup(const EditorState& state, SceneFileCommand& command);
        void drawOpenPathPopup(SceneFileCommand& command);
        void drawConfirmationPopup(const EditorState& editorState, SceneFileCommand& command);

        void drawSavePathPopup(const EditorState& editorState, SceneFileCommand& command);


    public:
        // Called from Editor toolbar; popups are drawn by draw() each frame.
        void requestOpenDialog(bool create = false);
        void requestSaveAsDialog();
        SceneFileCommand draw(const EditorState& editorState);
        void setFeedbackMessage(const std::string& message);
        const std::string& getFeedbackMessage() const;
        bool isModalInteractionActive() const;
        bool isStandaloneSaveRequested() const;
};
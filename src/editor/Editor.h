#pragma once

#include "panels/EditorPanel.h"
#include "EditorContext.h"
#include "graphics/ResourceManager.h"
#include <vector>
#include <memory>

namespace real
{
    class Editor
    {
    public:
        explicit Editor(SceneSession& session);
        void RequestClose();
        bool ShouldClose() const;
        void Init();
        void Render();
        const InputFrame& GetGameInput() const;

        void Shutdown();

    private:
        EditorContext m_Context;
        ResourceManager m_Resources;
        std::vector<std::unique_ptr<EditorPanel>> m_Panels;

        void DrawMenuBar();
        void DrawToolbar();
        void BuildDefaultLayout(unsigned int dockspaceId, float width, float height);

        enum class Action { None, New, Open, Close };

        enum class Dialog { None, Open, SaveAs, Unsaved, Replace, Error };
        Action m_Pending = Action::None;
        Dialog m_Dialog = Dialog::None;
        std::filesystem::path m_Path, m_OpenPath, m_SavePath;
        std::string m_Filename, m_Error;
        bool m_CloseRequested = false;
        bool m_ShouldClose = false;
        bool m_CheckGameDock = true;
        unsigned long long m_Generation = 0;
        void ResetInteraction();
        void BeginAction(Action action);
        void FinishAction();
        void BeginSave(bool saveAs);
        void SaveTo(const std::filesystem::path& path);
        void FileError(std::string message);
        void DrawFileDialog();
        void OpenPicker();
        bool m_ResetLayout = false;
    };
}

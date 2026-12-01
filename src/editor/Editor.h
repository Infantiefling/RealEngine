#pragma once

#include "panels/EditorPanel.h"
#include <vector>
#include <memory>

namespace real
{
    class Editor
    {
    public:
        void Init();
        void Render();
        void Shutdown();

    private:
        std::vector<std::unique_ptr<EditorPanel>> m_Panels;

        void DrawMenuBar();
        void DrawToolbar();
        void BuildDefaultLayout(unsigned int dockspaceId, float width, float height);

        bool m_IsPlaying = false;
        bool m_ResetLayout = false;
    };
}

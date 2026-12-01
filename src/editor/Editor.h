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
        explicit Editor(Scene& scene);
        void Init();
        void Render();
        void Shutdown();

    private:
        EditorContext m_Context;
        ResourceManager m_Resources;
        std::vector<std::unique_ptr<EditorPanel>> m_Panels;

        void DrawMenuBar();
        void DrawToolbar();
        void BuildDefaultLayout(unsigned int dockspaceId, float width, float height);

        bool m_IsPlaying = false;
        bool m_ResetLayout = false;
    };
}

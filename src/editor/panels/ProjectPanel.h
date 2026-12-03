#pragma once
#include "EditorPanel.h"
#include "../EditorContext.h"
#include "graphics/ResourceManager.h"

namespace real
{
    class ProjectPanel : public EditorPanel
    {
    public:
        ProjectPanel(ResourceManager& resources, EditorContext& context);
    protected:
        void DrawContent() override;
    private:
        ResourceManager& m_Resources;
        EditorContext& m_Context;
        std::filesystem::path m_Folder;
    };
}

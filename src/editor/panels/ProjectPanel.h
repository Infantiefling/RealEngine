#pragma once
#include "EditorPanel.h"
#include "graphics/ResourceManager.h"

namespace real
{
    class ProjectPanel : public EditorPanel
    {
    public:
        explicit ProjectPanel(ResourceManager& resources);
    protected:
        void DrawContent() override;
    private:
        ResourceManager& m_Resources;
        std::filesystem::path m_Folder;
    };
}

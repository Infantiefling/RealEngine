#pragma once
#include "EditorPanel.h"
#include "../EditorContext.h"
#include "graphics/ResourceManager.h"

namespace real
{
    class GamePanel : public EditorPanel
    {
    public:
        GamePanel(EditorContext& context, ResourceManager& resources);
        void Shutdown() override;
        static std::optional<Camera2D> FindCamera(const Scene& scene, Vector2 size);
    protected:
        void DrawContent() override;
    private:
        EditorContext& m_Context;
        ResourceManager& m_Resources;
        RenderTexture2D m_Target{};
    };
}

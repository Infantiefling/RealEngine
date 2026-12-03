#pragma once
#include "EditorPanel.h"
#include "../EditorContext.h"
#include "graphics/Renderer2D.h"

namespace real
{
    class ViewportPanel : public EditorPanel
    {
    public:
        ViewportPanel(EditorContext& context, ResourceManager& resources);
        void Shutdown() override;
        void ResetInteraction() override;
    protected:
        void DrawContent() override;
    private:
        enum class Tool { Move, Rotate, Scale };
        EditorContext& m_Context;
        ResourceManager& m_Resources;
        RenderTexture2D m_Target{};
        Camera2D m_Camera{{},{},0,1};

        enum class MoveHandle { None, Free, X, Y };
        static MoveHandle HitMoveHandle(Vector2 delta);
        MoveHandle m_MoveHandle = MoveHandle::None;
        Tool m_Tool = Tool::Move;
        std::optional<EntityId> m_Drag;
        Vector2 m_StartMouse{};
        TransformComponent m_StartTransform{};
        void HandleInput(Vector2 mouse, bool hovered, const std::vector<SceneSprite>& sprites);
        void DrawScene(const std::vector<SceneSprite>& sprites);
    };
}

#include "GamePanel.h"
#include "graphics/Renderer2D.h"
#include "imgui.h"
#include "rlImGui.h"
#include "rlgl.h"
#include <cmath>

namespace real
{
    GamePanel::GamePanel(EditorContext& context, ResourceManager& resources)
        : EditorPanel("Game"), m_Context(context), m_Resources(resources) {}

    std::optional<Camera2D> GamePanel::FindCamera(const Scene& scene, Vector2 size)
    {
        // GetEntities сортирует ID. Поворот вида обратен направлению мировой оси X камеры.
        for (auto id : scene.GetEntities())
        {
            const auto& entity = *scene.FindEntity(id);
            if (!entity.IsActive() || !entity.HasComponent<CameraComponent>()) continue;
            const auto& camera = entity.GetComponent<CameraComponent>();
            if (!camera.isPrimary || !(camera.zoom > 0) || !std::isfinite(camera.zoom)) continue;
            auto world = *scene.GetWorldTransform(id);
            float angle = (world.m0 == 0 && world.m1 == 0) ? 0 : std::atan2(world.m1,world.m0)*RAD2DEG;
            return Camera2D{{size.x/2,size.y/2},{world.m12,world.m13},-angle,camera.zoom};
        }
        return {};
    }

    void GamePanel::DrawContent()
    {
        auto available = ImGui::GetContentRegionAvail();
        int width = static_cast<int>(available.x), height = static_cast<int>(available.y);
        if (width < 1 || height < 1) return;
        auto& scene = m_Context.GetScene();
        auto camera = FindCamera(scene,{float(width),float(height)});
        if (!camera)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextWrapped("No active primary camera with positive zoom.");
            ImGui::PopStyleColor();
            return;
        }
        if (width != m_Target.texture.width || height != m_Target.texture.height)
        {
            Shutdown();
            m_Target = LoadRenderTexture(width,height);
            if (!IsRenderTextureValid(m_Target)) { Shutdown(); return; }
        }
        BeginTextureMode(m_Target);
        ClearBackground({31,33,38,255});
        rlColorMask(true,true,true,false);
        BeginMode2D(*camera);
        Renderer2D::Draw(scene,Renderer2D::Collect(scene),m_Resources);
        EndMode2D();
        m_Context.session.DrawHud({float(width),float(height)});
        rlColorMask(true,true,true,true);
        EndTextureMode();
        const auto origin = ImGui::GetCursorScreenPos();
        const auto mouse = ImGui::GetMousePos();
        if (m_Context.session.IsPlaying())
        {
            bool focused = ::IsWindowFocused() && ImGui::IsWindowFocused() && !ImGui::GetIO().WantTextInput
                && !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
            bool inside = ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(origin, {origin.x + width, origin.y + height});
            m_Context.gameInput = InputFrame::Capture(focused, inside, {mouse.x - origin.x, mouse.y - origin.y});
        }
        rlImGuiImageRect(&m_Target.texture,width,height,{0,-float(height),float(width),-float(height)});
    }

    void GamePanel::Shutdown()
    {
        if (m_Target.id) UnloadRenderTexture(m_Target);
        m_Target = {};
    }
}

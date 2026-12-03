#include "ViewportPanel.h"
#include "editor/EditorStyle.h"
#include "imgui.h"
#include "rlImGui.h"
#include "rlgl.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

namespace real
{
    ViewportPanel::ViewportPanel(EditorContext& context, ResourceManager& resources)
        : EditorPanel("Viewport"), m_Context(context), m_Resources(resources) {}

    void ViewportPanel::ResetInteraction() { m_Drag.reset(); m_MoveHandle = MoveHandle::None; }

    void ViewportPanel::Shutdown()
    {
        if (m_Target.id) UnloadRenderTexture(m_Target);
        m_Target = {};
    }

    static Vector2 Origin(const Scene& scene, EntityId id)
    {
        auto world = *scene.GetWorldTransform(id);
        return {world.m12, world.m13};
    }

    // Размеры в координатах изображения: масштаб камеры здесь не участвует.
    constexpr float arrowLength = 64;
    constexpr float gripRadius = 9;
    static float GizmoScale() { return ImGui::GetFontSize() / 16.0f; }

    ViewportPanel::MoveHandle ViewportPanel::HitMoveHandle(Vector2 delta)
    {
        if (std::abs(delta.x) <= gripRadius && std::abs(delta.y) <= gripRadius) return MoveHandle::Free;
        if (delta.x > 0 && delta.x <= arrowLength + 4 && std::abs(delta.y) <= 8) return MoveHandle::X;
        if (delta.y > 0 && delta.y <= arrowLength + 4 && std::abs(delta.x) <= 8) return MoveHandle::Y;
        return MoveHandle::None;
    }

    void ViewportPanel::DrawContent()
    {
        using EditorStyle::Icon;
        struct ToolButton { Tool tool; const char* name; const char* hint; Icon icon; };
        for (const auto& [tool, name, hint, icon] : {
            ToolButton{Tool::Move, "Move", "Move (G)", Icon::Move},
            ToolButton{Tool::Rotate, "Rotate", "Rotate (R)", Icon::Rotate},
            ToolButton{Tool::Scale, "Scale", "Scale (S)", Icon::Scale}})
        {
            if (tool != Tool::Move)
            {
                const auto edge = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
                if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x
                    + EditorStyle::ButtonWidth(name) <= edge) ImGui::SameLine();
            }
            if (EditorStyle::IconButton(name, icon, 0, m_Tool == tool)) { m_Tool = tool; m_Drag.reset(); }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s: drag the handle. F: focus selection.", hint);
        }
        const auto size = ImGui::GetContentRegionAvail();
        int width = static_cast<int>(size.x), height = static_cast<int>(size.y);
        if (width < 1 || height < 1) return;
        if (width != m_Target.texture.width || height != m_Target.texture.height)
        {
            Shutdown();
            m_Target = LoadRenderTexture(width,height);
            if (!IsRenderTextureValid(m_Target)) { Shutdown(); return; }
        }
        m_Camera.offset = {width * 0.5f, height * 0.5f};
        auto start = ImGui::GetCursorScreenPos();
        rlImGuiImageRect(&m_Target.texture, width, height, {0,-float(height),float(width),-float(height)});
        // Отдельный элемент ввода удерживает мышь при перетаскивании за границу панели.
        ImGui::SetCursorScreenPos(start);
        ImGui::InvisibleButton("##Canvas", ImVec2(float(width),float(height)),
            ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonMiddle);
        auto cursor = ImGui::GetMousePos();
        auto sprites = Renderer2D::Collect(m_Context.GetScene());
        if (!m_Context.session.IsPlaying()) HandleInput({cursor.x-start.x,cursor.y-start.y}, ImGui::IsItemHovered(), sprites);
        if (m_Drag) sprites = Renderer2D::Collect(m_Context.GetScene());
        BeginTextureMode(m_Target);
        ClearBackground(EditorStyle::canvas);
        // Содержимое холста уже смешано с фоном; при выводе в ImGui холст непрозрачен.
        rlColorMask(true,true,true,false);
        DrawScene(sprites);
        rlDrawRenderBatchActive();
        rlColorMask(true,true,true,true);
        EndTextureMode();
    }

    void ViewportPanel::HandleInput(Vector2 mouse, bool hovered, const std::vector<SceneSprite>& sprites)
    {
        auto& scene = m_Context.GetScene();
        auto& io = ImGui::GetIO();
        bool focused = ImGui::IsWindowFocused();
        if (!focused || !ImGui::IsMouseDown(ImGuiMouseButton_Left) || m_Drag != m_Context.selected)
            m_Drag.reset();
        bool canvasActive = ImGui::IsItemActive();
        if ((!hovered && !canvasActive && !m_Drag) || io.WantTextInput ||
            (ImGui::IsAnyItemActive() && !canvasActive)) return;

        if ((hovered || canvasActive) && !m_Drag)
        {
            if (canvasActive && ImGui::IsMouseDragging(ImGuiMouseButton_Middle,0))
                m_Camera.target = Vector2Subtract(m_Camera.target, {io.MouseDelta.x/m_Camera.zoom,io.MouseDelta.y/m_Camera.zoom});
            auto anchor = GetScreenToWorld2D(mouse,m_Camera);
            m_Camera.zoom = std::clamp(m_Camera.zoom * std::pow(1.2f,io.MouseWheel),0.125f,16.f);
            m_Camera.target = Vector2Add(m_Camera.target,Vector2Subtract(anchor,GetScreenToWorld2D(mouse,m_Camera)));
            if (focused && !io.KeyCtrl && !io.KeyAlt && !io.KeySuper)
            {
                if (ImGui::IsKeyPressed(ImGuiKey_G)) m_Tool = Tool::Move;
                if (ImGui::IsKeyPressed(ImGuiKey_R)) m_Tool = Tool::Rotate;
                if (ImGui::IsKeyPressed(ImGuiKey_S)) m_Tool = Tool::Scale;
                if (ImGui::IsKeyPressed(ImGuiKey_F) && m_Context.selected && scene.FindEntity(*m_Context.selected))
                    m_Camera.target = Origin(scene,*m_Context.selected);
            }
        }
        auto point = GetScreenToWorld2D(mouse,m_Camera);
        auto* selected = m_Context.selected ? scene.FindEntity(*m_Context.selected) : nullptr;
        if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            if (selected)
            {
                auto center = GetWorldToScreen2D(Origin(scene,selected->GetId()),m_Camera);
                auto delta = Vector2Subtract(mouse,center);
                m_MoveHandle = HitMoveHandle(Vector2Scale(delta, 1.0f/GizmoScale()));
                auto handle = Vector2{24,-24};
                bool hit = m_Tool == Tool::Move ? m_MoveHandle != MoveHandle::None :
                    m_Tool == Tool::Rotate ? std::abs(Vector2Length(delta)-30) <= 6 :
                    Vector2Distance(delta,handle) <= 8;
                if (hit && Renderer2D::ToParentSpace(scene,selected->GetId(),point))
                {
                    m_Drag = selected->GetId();
                    m_StartMouse = point;
                    m_StartTransform = selected->GetComponent<TransformComponent>();
                }
            }
            if (!m_Drag)
            {
                m_Context.selected = Renderer2D::Pick(sprites,point);
                if (!m_Context.selected)
                {
                    for (auto id : scene.GetEntities())
                    {
                        auto& entity = *scene.FindEntity(id);
                        if (entity.IsActive() && !entity.HasComponent<SpriteRendererComponent>() &&
                            Vector2Distance(point,Origin(scene,id))*m_Camera.zoom <= 7) m_Context.selected = id;
                    }
                }
            }
        }

        if (!m_Drag || !selected) return;
        if (m_Tool == Tool::Move)
        {
            if (m_MoveHandle == MoveHandle::X) point.y = m_StartMouse.y;
            if (m_MoveHandle == MoveHandle::Y) point.x = m_StartMouse.x;
        }

        auto local = Renderer2D::ToParentSpace(scene,*m_Drag,point);
        auto start = Renderer2D::ToParentSpace(scene,*m_Drag,m_StartMouse);
        if (!local || !start) return;

        auto& transform = selected->GetComponent<TransformComponent>();
        const auto before = transform;

        if (m_Tool == Tool::Move)
            transform.position = Vector2Add(m_StartTransform.position,Vector2Subtract(*local,*start));
        else if (m_Tool == Tool::Rotate)
        {
            auto a = Vector2Subtract(*start,m_StartTransform.position);
            auto b = Vector2Subtract(*local,m_StartTransform.position);
            if (Vector2LengthSqr(b) > 1e-10f)
                transform.rotation = m_StartTransform.rotation + Vector2Angle(a,b)*RAD2DEG;
        }
        else
        {
            // Равномерный множитель обеих локальных осей относительно центра объекта.
            auto center = Origin(scene,*m_Drag);
            float radius = Vector2Distance(m_StartMouse,center);
            if (radius > 0) transform.scale = Vector2Scale(m_StartTransform.scale,
                std::clamp(Vector2Distance(point,center)/radius,0.001f,1000.f));
        }

        m_Context.dirty |= before.position.x != transform.position.x || before.position.y != transform.position.y ||
            before.rotation != transform.rotation || before.scale.x != transform.scale.x || before.scale.y != transform.scale.y;
    }

    void ViewportPanel::DrawScene(const std::vector<SceneSprite>& sprites)
    {
        auto& scene = m_Context.GetScene();
        Vector2 zero = GetWorldToScreen2D({},m_Camera);
        float step = 64 * m_Camera.zoom;
        while (step < 24) step *= 2;
        while (step > 96) step *= 0.5f;

        int width = m_Target.texture.width, height = m_Target.texture.height;
        const auto drawGrid = [&](float spacing, Color color)
        {
            for (float x = std::fmod(zero.x, spacing); x < width; x += spacing)
                DrawLineV({x,0}, {x,float(height)}, color);
            for (float y = std::fmod(zero.y, spacing); y < height; y += spacing)
                DrawLineV({0,y}, {float(width),y}, color);
        };

        drawGrid(step, EditorStyle::grid);
        drawGrid(step * 4, EditorStyle::majorGrid);
        DrawLineV({0,zero.y}, {float(width),zero.y}, EditorStyle::gridX);
        DrawLineV({zero.x,0}, {zero.x,float(height)}, EditorStyle::gridY);

        BeginMode2D(m_Camera);
        for (auto id : scene.GetEntities())
        {
            const auto& entity = *scene.FindEntity(id);
            if (entity.IsActive() && !entity.HasComponent<SpriteRendererComponent>())
            {
                auto center = Origin(scene,id);
                DrawCircleLinesV(center,5/m_Camera.zoom,GRAY);
            }
        }

        Renderer2D::Draw(scene,sprites,m_Resources);

        auto* selected = m_Context.selected ? scene.FindEntity(*m_Context.selected) : nullptr;
        if (selected)
        {
            auto world = *scene.GetWorldTransform(selected->GetId());
            if (selected->HasComponent<SpriteRendererComponent>())
            {
                auto q = Renderer2D::TransformBox(world,selected->GetComponent<SpriteRendererComponent>().size);
                for (int i=0;i<4;++i) DrawLineEx(q[i],q[(i+1)%4],1.5f/m_Camera.zoom,EditorStyle::selection);
            }
            if (selected->HasComponent<BoxColliderComponent>())
            {
                auto& box = selected->GetComponent<BoxColliderComponent>();
                auto q = Renderer2D::TransformBox(world,box.size,box.offset);
                Color color = !box.enabled ? GRAY : (box.isTrigger ? ORANGE : LIME);
                DrawRectangleLinesEx(Geometry2D::Bounds(q),1/m_Camera.zoom,color);
            }
        }
        EndMode2D();
        if (!selected) return;

        auto center = GetWorldToScreen2D(Origin(scene,selected->GetId()),m_Camera);
        if (m_Tool == Tool::Move)
        {
            const float s = GizmoScale();
            for (auto axis : {Vector2{1,0},Vector2{0,1}})
            {
                Color color = axis.x ? EditorStyle::axisX : EditorStyle::axisY;
                auto tip = Vector2Add(center,Vector2Scale(axis,arrowLength*s));
                auto base = Vector2Subtract(tip,Vector2Scale(axis,13*s));
                auto wing = Vector2Scale(Vector2{-axis.y,axis.x},7*s);
                DrawLineEx(center,base,4*s,color);
                DrawTriangle(tip,Vector2Subtract(base,wing),Vector2Add(base,wing),color);
            }

            auto r = gripRadius*s;
            Rectangle grip{center.x-r,center.y-r,2*r,2*r};
            DrawRectangleRec(grip, EditorStyle::gripFill);
            DrawRectangleLinesEx(grip,2*s,EditorStyle::selection);
            return;
        }

        DrawCircleLinesV(center,5,EditorStyle::selection);
        if (m_Tool == Tool::Rotate) DrawCircleLinesV(center,30,EditorStyle::selection);
        else
        {
            auto end = Vector2Add(center,{24,-24});
            DrawLineEx(center,end,2,EditorStyle::selection);
            DrawRectangleV({end.x-4,end.y-4},{8,8},EditorStyle::selection);
        }
    }
}

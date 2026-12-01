#include "InspectorPanel.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "misc/cpp/imgui_stdlib.h"

namespace real
{
    static bool BeginFields()
    {
        bool stacked = ImGui::GetContentRegionAvail().x < ImGui::GetFontSize()*16;
        if (!ImGui::BeginTable(stacked ? "StackedFields" : "Fields", stacked ? 1 : 2,
            ImGuiTableFlags_SizingStretchProp)) return false;
        if (stacked) return true;
        ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthStretch, 0.40f);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 0.60f);
        return true;
    }

    static void Field(const char* label)
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::AlignTextToFramePadding();
        ImGui::TextWrapped("%s", label);
        if (ImGui::TableGetColumnCount() == 1)
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
        }
        else ImGui::TableSetColumnIndex(1);
        ImGui::SetNextItemWidth(-1);
    }

    static void DrawVector(const char* label, Vector2& vector)
    {
        Field(label);
        ImGui::PushID(label);
        const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
        const float axisWidth = ImGui::CalcTextSize("X").x;
        const float width = ImMax(1.0f, (ImGui::GetContentRegionAvail().x - 2 * axisWidth - 3 * gap) * 0.5f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("X");
        ImGui::SameLine(0, gap);
        bool twoRows = width < ImGui::CalcTextSize("-1.23456e+38").x + ImGui::GetStyle().FramePadding.x*2;
        ImGui::SetNextItemWidth(twoRows ? -1.0f : width);
        ImGui::DragFloat("##X", &vector.x, 0.1f, 0, 0, "%.6g");
        if (!twoRows) ImGui::SameLine(0, gap);
        ImGui::TextUnformatted("Y");
        ImGui::SameLine(0, gap);
        ImGui::SetNextItemWidth(-1);
        ImGui::DragFloat("##Y", &vector.y, 0.1f, 0, 0, "%.6g");
        ImGui::PopID();
    }

    static void DrawFields(TransformComponent& value)
    {
        DrawVector("Local Position", value.position);
        Field("Rotation (degrees)");
        ImGui::DragFloat("##Rotation (degrees)", &value.rotation);
        DrawVector("Scale", value.scale);
    }

    static void DrawFields(SpriteRendererComponent& value)
    {
        Field("Texture Path");
        ImGui::InputText("##Texture Path", &value.texturePath);
        if (ImGui::BeginDragDropTarget())
        {
            if (auto* payload = ImGui::AcceptDragDropPayload("REAL_TEXTURE"))
                value.texturePath = static_cast<const char*>(payload->Data);
            ImGui::EndDragDropTarget();
        }
        DrawVector("Size", value.size);
        auto color = ColorNormalize(value.tint);
        float rgb[]{color.x, color.y, color.z};
        Field("Tint");
        if (ImGui::ColorEdit3("##Tint", rgb, ImGuiColorEditFlags_NoInputs))
        {
            auto tint = ColorFromNormalized({rgb[0],rgb[1],rgb[2],1});
            tint.a = value.tint.a;
            value.tint = tint;
        }
        Field("Opacity");
        float opacity = value.tint.a * (100.0f/255.0f);
        if (ImGui::SliderFloat("##Opacity",&opacity,0,100,"%.0f%%",ImGuiSliderFlags_AlwaysClamp))
            value.tint.a = static_cast<unsigned char>(opacity * 2.55f + 0.5f);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Fill opacity, or a multiplier for the texture's own alpha.");
        Field("Layer");
        ImGui::InputInt("##Layer", &value.layer, 0, 0);
        Field("Visible");
        ImGui::Checkbox("##Visible", &value.visible);
        Field("Flip X");
        ImGui::Checkbox("##Flip X", &value.flipX);
        Field("Flip Y");
        ImGui::Checkbox("##Flip Y", &value.flipY);
    }

    static void DrawFields(BoxColliderComponent& value)
    {
        DrawVector("Size", value.size);
        DrawVector("Offset", value.offset);
        Field("Trigger");
        ImGui::Checkbox("##Trigger", &value.isTrigger);
        Field("Enabled");
        ImGui::Checkbox("##Enabled", &value.enabled);
    }

    static void DrawFields(RigidbodyComponent& value)
    {
        int type = static_cast<int>(value.bodyType);
        const char* names[]{"Static", "Dynamic", "Kinematic"};
        Field("Body Type");
        if (ImGui::Combo("##Body Type", &type, names, 3)) value.bodyType = static_cast<BodyType>(type);
        ImGui::BeginDisabled(value.bodyType == BodyType::Static);
        DrawVector("Velocity", value.velocity);
        ImGui::EndDisabled();
        Field("Mass");
        ImGui::DragFloat("##Mass", &value.mass, 0.1f);
        Field("Gravity Scale");
        ImGui::DragFloat("##Gravity Scale", &value.gravityScale, 0.1f);
    }

    static void DrawFields(CameraComponent& value)
    {
        Field("Zoom");
        ImGui::DragFloat("##Zoom", &value.zoom, 0.01f);
        Field("Primary");
        ImGui::Checkbox("##Primary", &value.isPrimary);
    }

    static void DrawFields(ScriptComponent& value)
    {
        Field("Script Name");
        ImGui::InputText("##Script Name", &value.scriptName);
        Field("Enabled");
        ImGui::Checkbox("##Enabled", &value.enabled);
    }

    template<class T>
    static void DrawComponent(Scene& scene, Entity& entity, const char* label)
    {
        ImGui::PushID(label);
        if (!entity.HasComponent<T>())
        {
            if (ImGui::Button((std::string("Add ") + label).c_str())) entity.AddComponent<T>();
        }
        else
        {
            constexpr bool removable = !std::is_same_v<T, TransformComponent>;
            bool visible = true;
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(34, 34, 35, 255));
            ImGui::BeginChild("Section", ImVec2(0, 0),
                ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
            ImGui::PushStyleColor(ImGuiCol_Header, IM_COL32(49, 49, 51, 255));
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, IM_COL32(60, 60, 62, 255));
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, IM_COL32(67, 67, 69, 255));
            const bool expanded = ImGui::CollapsingHeader(label, removable ? &visible : nullptr,
                ImGuiTreeNodeFlags_DefaultOpen);
            ImGui::PopStyleColor(3);

            if constexpr (removable)
            {
                // CollapsingHeader восстанавливает описание заголовка после отрисовки крестика.
                const auto closeId = ImGui::GetIDWithSeed("#CLOSE", nullptr, ImGui::GetID(label));
                if (ImGui::GetHoveredID() == closeId) ImGui::SetTooltip("Remove Component");
                if (!visible) entity.RemoveComponent<T>();
            }

            if (expanded && visible && BeginFields())
            {
                DrawFields(entity.GetComponent<T>());
                if constexpr (std::is_same_v<T, TransformComponent>)
                {
                    if (const auto world = scene.GetWorldTransform(entity.GetId()))
                    {
                        Field("World Position");
                        ImGui::TextWrapped("X %.2f  Y %.2f", world->m12, world->m13);
                    }
                }
                ImGui::EndTable();
            }
            ImGui::EndChild();
            ImGui::PopStyleColor();
        }
        ImGui::PopID();
    }

    InspectorPanel::InspectorPanel(EditorContext& context)
        : EditorPanel("Inspector"), m_Context(context) {}

    void InspectorPanel::DrawContent()
    {
        auto* entity = m_Context.selected ? m_Context.scene.FindEntity(*m_Context.selected) : nullptr;
        if (!entity)
        {
            m_Context.selected.reset();
            ImGui::TextDisabled("No entity selected");
            return;
        }
        ImGui::PushID(std::to_string(entity->GetId()).c_str());
        auto name = entity->GetName();
        auto tag = entity->GetTag();
        bool active = entity->IsActive();
        if (BeginFields())
        {
            Field("Name");
            if (ImGui::InputText("##Name", &name)) entity->SetName(name);
            Field("Tag");
            if (ImGui::InputText("##Tag", &tag)) entity->SetTag(tag);
            Field("Active");
            if (ImGui::Checkbox("##Active", &active)) entity->SetActive(active);
            ImGui::EndTable();
        }
        DrawComponent<TransformComponent>(m_Context.scene, *entity, "Transform");
        DrawComponent<SpriteRendererComponent>(m_Context.scene, *entity, "Sprite Renderer");
        DrawComponent<BoxColliderComponent>(m_Context.scene, *entity, "Box Collider");
        DrawComponent<RigidbodyComponent>(m_Context.scene, *entity, "Rigidbody");
        DrawComponent<CameraComponent>(m_Context.scene, *entity, "Camera");
        DrawComponent<ScriptComponent>(m_Context.scene, *entity, "Script");
        ImGui::PopID();
    }
}

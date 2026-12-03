#include "InspectorPanel.h"
#include "editor/EditorStyle.h"
#include <algorithm>
#include <limits>
#include "imgui.h"
#include "imgui_internal.h"
#include "misc/cpp/imgui_stdlib.h"

namespace real
{
    static bool BeginFields(float minWidthInEm = 16.0f)
    {
        bool stacked = ImGui::GetContentRegionAvail().x < ImGui::GetFontSize() * minWidthInEm;
        if (!ImGui::BeginTable(stacked ? "StackedFields" : "Fields", stacked ? 1 : 2,
            ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoSavedSettings)) return false;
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

    static bool DrawVector(const char* label, Vector2& vector)
    {
        bool changed = false;

        Field(label);
        ImGui::PushID(label);
        const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
        const float axisWidth = ImGui::CalcTextSize("X").x;
        const float width = ImMax(1.0f, (ImGui::GetContentRegionAvail().x - 2 * axisWidth - 3 * gap) * 0.5f);
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(EditorStyle::Tint(EditorStyle::axisX), "X");

        ImGui::SameLine(0, gap);
        bool twoRows = width < ImGui::CalcTextSize("-1.23456e+38").x + ImGui::GetStyle().FramePadding.x*2;
        ImGui::SetNextItemWidth(twoRows ? -1.0f : width);
        changed |= ImGui::DragFloat("##X", &vector.x, 0.1f, 0, 0, "%.6g");
        if (!twoRows) ImGui::SameLine(0, gap);

        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(EditorStyle::Tint(EditorStyle::axisY), "Y");
        ImGui::SameLine(0, gap);
        ImGui::SetNextItemWidth(-1);
        changed |= ImGui::DragFloat("##Y", &vector.y, 0.1f, 0, 0, "%.6g");

        ImGui::PopID();
        return changed;
    }

    static bool DrawFields(TransformComponent& value)
    {
        bool changed = false;

        changed |= DrawVector("Local Position", value.position);

        Field("Rotation (degrees)");
        changed |= ImGui::DragFloat("##Rotation (degrees)", &value.rotation);

        changed |= DrawVector("Scale", value.scale);
        return changed;
    }

    static bool DrawFields(SpriteRendererComponent& value)
    {
        bool changed = false;

        Field("Texture Path");
        changed |= ImGui::InputText("##Texture Path", &value.texturePath);

        if (ImGui::BeginDragDropTarget())
        {
            if (auto* payload = ImGui::AcceptDragDropPayload("REAL_TEXTURE"))
            {
                value.texturePath = static_cast<const char*>(payload->Data);
                changed = true;
            }
            ImGui::EndDragDropTarget();
        }

        changed |= DrawVector("Size", value.size);

        auto color = ColorNormalize(value.tint);
        float rgb[]{color.x, color.y, color.z};
        Field("Tint");
        bool tintChanged = ImGui::ColorEdit3("##Tint", rgb, ImGuiColorEditFlags_NoInputs);
        changed |= tintChanged;
        if (tintChanged)
        {
            auto tint = ColorFromNormalized({rgb[0],rgb[1],rgb[2],1});
            tint.a = value.tint.a;
            value.tint = tint;
        }

        Field("Opacity");
        float opacity = value.tint.a * (100.0f/255.0f);
        bool opacityChanged = ImGui::SliderFloat("##Opacity",&opacity,0,100,"%.0f%%",ImGuiSliderFlags_AlwaysClamp);
        changed |= opacityChanged;
        if (opacityChanged)
            value.tint.a = static_cast<unsigned char>(opacity * 2.55f + 0.5f);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Fill opacity, or a multiplier for the texture's own alpha.");

        Field("Layer");
        changed |= ImGui::InputInt("##Layer", &value.layer, 0, 0);

        Field("Visible");
        changed |= ImGui::Checkbox("##Visible", &value.visible);

        Field("Flip X");
        changed |= ImGui::Checkbox("##Flip X", &value.flipX);
        Field("Flip Y");
        changed |= ImGui::Checkbox("##Flip Y", &value.flipY);

        return changed;
    }

    static bool DrawFields(BoxColliderComponent& value)
    {
        bool changed = false;
        if (DrawVector("Size", value.size))
        {
            value.size.x = std::max(0.001f,value.size.x);
            value.size.y = std::max(0.001f,value.size.y);
            changed = true;
        }

        changed |= DrawVector("Offset", value.offset);
        Field("Trigger");
        changed |= ImGui::Checkbox("##Trigger", &value.isTrigger);
        Field("Enabled");
        changed |= ImGui::Checkbox("##Enabled", &value.enabled);
        return changed;
    }

    static bool DrawFields(RigidbodyComponent& value)
    {
        bool changed = false;
        int type = static_cast<int>(value.bodyType);
        const char* names[]{"Static", "Dynamic", "Kinematic"};
        Field("Body Type");
        bool typeChanged = ImGui::Combo("##Body Type", &type, names, 3);
        changed |= typeChanged;
        if (typeChanged) value.bodyType = static_cast<BodyType>(type);

        ImGui::BeginDisabled(value.bodyType == BodyType::Static);
        changed |= DrawVector("Velocity", value.velocity);
        ImGui::EndDisabled();

        Field("Mass");
        changed |= ImGui::DragFloat("##Mass", &value.mass, 0.1f, 0.001f, std::numeric_limits<float>::max(), "%.3f", ImGuiSliderFlags_AlwaysClamp);
        Field("Gravity Scale");
        changed |= ImGui::DragFloat("##Gravity Scale", &value.gravityScale, 0.1f);

        return changed;
    }

    static bool DrawFields(CameraComponent& value)
    {
        bool changed = false;
        Field("Zoom");
        changed |= ImGui::DragFloat("##Zoom", &value.zoom, 0.01f);

        Field("Primary");
        changed |= ImGui::Checkbox("##Primary", &value.isPrimary);
        return changed;
    }

    static bool DrawFields(ScriptComponent& value, const ScriptRegistry& registry)
    {
        bool changed = false;
        Field("Script Name");
        const char* preview = value.scriptName.empty() ? "None" : value.scriptName.c_str();
        if (ImGui::BeginCombo("##Script Name", preview))
        {
            if (ImGui::Selectable("None", value.scriptName.empty())) { value.scriptName.clear(); changed = true; }
            for (const auto& name : registry.Names())
                if (ImGui::Selectable(name.c_str(), name == value.scriptName)) { value.scriptName = name; changed = true; }
            ImGui::EndCombo();
        }

        if (!value.scriptName.empty() && !registry.Contains(value.scriptName))
        {
            ImGui::PushStyleColor(ImGuiCol_Text, EditorStyle::warning);
            ImGui::TextWrapped("Unregistered script: %s", value.scriptName.c_str());
            ImGui::PopStyleColor();
        }
        Field("Enabled");
        changed |= ImGui::Checkbox("##Enabled", &value.enabled);
        return changed;
    }

    template<class T, class... Args>
    static void DrawComponent(Scene& scene, Entity& entity, const char* label, bool& dirty, const Args&... args)
    {
        if (!entity.HasComponent<T>()) return;
        ImGui::PushID(label);
        constexpr bool removable = !std::is_same_v<T, TransformComponent>;
        bool visible = true;
        ImGui::BeginChild("Section", ImVec2(0, 0),
            ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysUseWindowPadding);
        ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
        const bool expanded = ImGui::CollapsingHeader(label, removable ? &visible : nullptr,
            ImGuiTreeNodeFlags_DefaultOpen);
        ImGui::PopStyleColor();

        if constexpr (removable)
        {
            // CollapsingHeader восстанавливает описание заголовка после отрисовки крестика.
            const auto closeId = ImGui::GetIDWithSeed("#CLOSE", nullptr, ImGui::GetID(label));
            if (ImGui::GetHoveredID() == closeId) ImGui::SetTooltip("Remove Component");
            if (!visible) { entity.RemoveComponent<T>(); dirty = true; }
        }

        if (expanded && visible && BeginFields())
        {
            dirty |= DrawFields(entity.GetComponent<T>(), args...);
            if constexpr (std::is_same_v<T, TransformComponent>)
            {
                if (const auto world = scene.GetWorldTransform(entity.GetId()))
                {
                    Field("World Position");
                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("X %.2f  Y %.2f", world->m12, world->m13);
                    ImGui::PopStyleColor();
                }
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
        ImGui::PopID();
    }

    template<class T>
    static void AddComponent(Entity& entity, const char* label, bool& dirty)
    {
        if (ImGui::MenuItem(label, nullptr, false, !entity.HasComponent<T>()))
        {
            entity.AddComponent<T>();
            dirty = true;
        }
    }

    InspectorPanel::InspectorPanel(EditorContext& context)
        : EditorPanel("Inspector"), m_Context(context) {}

    void InspectorPanel::DrawContent()
    {
        auto* entity = m_Context.selected ? m_Context.GetScene().FindEntity(*m_Context.selected) : nullptr;
        if (!entity)
        {
            m_Context.selected.reset();
            ImGui::TextDisabled("No entity selected");
            return;
        }
        ImGui::PushID(std::to_string(entity->GetId()).c_str());
        const auto& style = ImGui::GetStyle();
        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, {style.CellPadding.x, style.CellPadding.y * 0.67f});
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {style.FramePadding.x, style.FramePadding.y * 0.75f});
        const bool playing = m_Context.session.IsPlaying();
        ImGui::SeparatorText(playing ? "Runtime (read-only)" : "Entity");
        if (playing && entity->HasComponent<RigidbodyComponent>())
        {
            auto& body = entity->GetComponent<RigidbodyComponent>();
            auto velocity = m_Context.session.GetPhysics()->GetVelocity(entity->GetId()).value_or(Vector2{});
            ImGui::TextWrapped("Velocity: X %.3f  Y %.3f",velocity.x,velocity.y);
            ImGui::Text("Is Grounded: %s",body.isGrounded ? "Yes" : "No");
        }
        auto name = entity->GetName();
        auto tag = entity->GetTag();
        bool active = entity->IsActive();
        if (BeginFields(13.5f))
        {
            Field("Name");
            if (ImGui::InputText("##Name", &name)) { entity->SetName(name); m_Context.dirty = true; }
            Field("Tag");
            if (ImGui::InputText("##Tag", &tag)) { entity->SetTag(tag); m_Context.dirty = true; }
            Field("Active");
            if (ImGui::Checkbox("##Active", &active)) { entity->SetActive(active); m_Context.dirty = true; }
            ImGui::EndTable();
        }
        if (!playing)
        {
            const float available = ImGui::GetContentRegionAvail().x;
            const auto label = available >= EditorStyle::ButtonWidth("Add Component") ? "Add Component" : "Add";
            if (EditorStyle::IconButton(label, EditorStyle::Icon::Add, available))
                ImGui::OpenPopup("Component Types");
            if (ImGui::BeginPopup("Component Types"))
            {
                AddComponent<SpriteRendererComponent>(*entity, "Sprite Renderer", m_Context.dirty);
                AddComponent<BoxColliderComponent>(*entity, "Box Collider", m_Context.dirty);
                AddComponent<RigidbodyComponent>(*entity, "Rigidbody", m_Context.dirty);
                AddComponent<CameraComponent>(*entity, "Camera", m_Context.dirty);
                AddComponent<ScriptComponent>(*entity, "Script", m_Context.dirty);
                ImGui::EndPopup();
            }
        }
        DrawComponent<TransformComponent>(m_Context.GetScene(), *entity, "Transform", m_Context.dirty);
        DrawComponent<SpriteRendererComponent>(m_Context.GetScene(), *entity, "Sprite Renderer", m_Context.dirty);
        DrawComponent<BoxColliderComponent>(m_Context.GetScene(), *entity, "Box Collider", m_Context.dirty);
        DrawComponent<RigidbodyComponent>(m_Context.GetScene(), *entity, "Rigidbody", m_Context.dirty);
        DrawComponent<CameraComponent>(m_Context.GetScene(), *entity, "Camera", m_Context.dirty);
        DrawComponent<ScriptComponent>(m_Context.GetScene(), *entity, "Script", m_Context.dirty, m_Context.session.GetRegistry());
        ImGui::PopStyleVar(2);
        ImGui::PopID();
    }
}

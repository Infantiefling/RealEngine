#include "HierarchyPanel.h"
#include "editor/EditorStyle.h"
#include "imgui.h"
#include <limits>
#include "misc/cpp/imgui_stdlib.h"

namespace real
{
    HierarchyPanel::HierarchyPanel(EditorContext& context)
        : EditorPanel("Hierarchy"), m_Context(context) {}

    void HierarchyPanel::ResetInteraction()
    {
        m_RenameTarget.reset();
        m_DeleteTarget.reset();
        m_ExpandTarget.reset();
        m_FocusRename = false;
        m_NewName.clear();
    }

    void HierarchyPanel::BeginRename(const Entity& entity)
    {
        m_Context.selected = entity.GetId();
        m_RenameTarget = entity.GetId();
        m_NewName = entity.GetName();
        m_FocusRename = true;
    }

    void HierarchyPanel::DrawNode(EntityId id)
    {
        auto& scene = m_Context.GetScene();
        auto* entity = scene.FindEntity(id);
        const auto children = scene.GetChildren(id);
        ImGui::PushID(std::to_string(id).c_str());
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding;
        if (children.empty()) flags |= ImGuiTreeNodeFlags_Leaf;
        if (m_Context.selected == id) flags |= ImGuiTreeNodeFlags_Selected;
        if (m_ExpandTarget == id)
        {
            ImGui::SetNextItemOpen(true);
            m_ExpandTarget.reset();
        }
        const bool renaming = m_RenameTarget == id;
        if (m_FocusRename && m_RenameTarget && scene.IsDescendantOf(*m_RenameTarget, id))
            ImGui::SetNextItemOpen(true);
        if (renaming)
        {
            flags &= ~ImGuiTreeNodeFlags_SpanAvailWidth;
            flags |= ImGuiTreeNodeFlags_NoTreePushOnOpen;
        }
        if (!entity->IsActive()) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        const bool open = ImGui::TreeNodeEx("node", flags, "%s", renaming ? "" : entity->GetName().c_str());
        if (!entity->IsActive()) ImGui::PopStyleColor();

        if (m_Context.session.IsPlaying())
        {
            if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) m_Context.selected = id;
        }
        else if (renaming)
        {
            ImGui::SameLine(0, 0);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(3, 0));
            ImGui::SetNextItemWidth(-1);
            if (m_FocusRename)
            {
                ImGui::SetKeyboardFocusHere();
                m_FocusRename = false;
            }
            const bool submitted = ImGui::InputText("##Name", &m_NewName,
                ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
            if (submitted)
            {
                m_Context.dirty |= entity->GetName() != m_NewName;
                entity->SetName(m_NewName);
                m_RenameTarget.reset();
            }
            else if (ImGui::IsItemDeactivated() || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            {
                m_RenameTarget.reset();
            }
            ImGui::PopStyleVar();
            if (open) ImGui::TreePush("node");
        }
        else
        {
            if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
            {
                m_Context.selected = id;
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) BeginRename(*entity);
            }

            if (ImGui::BeginDragDropSource())
            {
                ImGui::SetDragDropPayload("REAL_ENTITY", &id, sizeof(id));
                ImGui::TextUnformatted(entity->GetName().c_str());
                ImGui::EndDragDropSource();
            }
            if (ImGui::BeginDragDropTarget())
            {
                if (const auto* payload = ImGui::AcceptDragDropPayload("REAL_ENTITY"))
                    if (scene.SetParent(*static_cast<const EntityId*>(payload->Data), id))
                    { m_ExpandTarget = id; m_Context.dirty = true; }
                ImGui::EndDragDropTarget();
            }
            if (ImGui::BeginPopupContextItem("Actions"))
            {
                if (ImGui::MenuItem("Create Child",nullptr,false,scene.GetLastId() < std::numeric_limits<EntityId>::max()))
                {
                    auto child = scene.CreateEntity().GetId();
                    scene.SetParent(child, id);
                    m_Context.dirty = true;
                    m_ExpandTarget = id;
                    m_Context.selected = child;
                }
                if (ImGui::MenuItem("Rename")) BeginRename(*entity);
                if (ImGui::MenuItem("Remove Parent", nullptr, false, scene.GetParent(id).has_value()))
                    m_Context.dirty |= scene.RemoveParent(id);
                if (ImGui::MenuItem("Delete")) m_DeleteTarget = id;
                ImGui::EndPopup();
            }
        }
        if (open)
        {
            for (auto child : children) DrawNode(child);
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    void HierarchyPanel::DrawContent()
    {
        auto& scene = m_Context.GetScene();
        const auto drawTree = [&]
        {
            const auto& style = ImGui::GetStyle();
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {style.FramePadding.x, style.FramePadding.y * 0.5f});
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {style.ItemSpacing.x, style.ItemSpacing.y * 0.5f});
            for (auto id : scene.GetRootEntities()) DrawNode(id);
            ImGui::PopStyleVar(2);
        };
        if (m_Context.session.IsPlaying())
        {
            ImGui::SeparatorText("Scene");
            drawTree();
            return;
        }
        ImGui::BeginDisabled(scene.GetLastId() == std::numeric_limits<EntityId>::max());
        const float available = ImGui::GetContentRegionAvail().x;
        const char* create = available >= EditorStyle::ButtonWidth("Create Empty Entity")
            ? "Create Empty Entity" : "Create Entity";
        if (EditorStyle::IconButton(create, EditorStyle::Icon::Add, available))
        {
            m_Context.selected = scene.CreateEntity().GetId();
            m_Context.dirty = true;
        }
        ImGui::EndDisabled();
        if (m_RenameTarget && (!scene.FindEntity(*m_RenameTarget) ||
            !ImGui::IsWindowFocused() || m_Context.selected != m_RenameTarget))
        {
            m_RenameTarget.reset();
            m_FocusRename = false;
        }

        if (!m_RenameTarget && !m_DeleteTarget && ImGui::IsWindowFocused() &&
            !ImGui::IsAnyItemActive() && !ImGui::GetIO().WantTextInput &&
            !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))
        {
            if (auto* selected = m_Context.selected ? scene.FindEntity(*m_Context.selected) : nullptr)
            {
                if (ImGui::IsKeyPressed(ImGuiKey_F2, false)) BeginRename(*selected);
                else if (ImGui::IsKeyPressed(ImGuiKey_Delete, false)) m_DeleteTarget = selected->GetId();
            }
        }

        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, EditorStyle::accent);
        ImGui::Selectable("Scene", false, 0, {0, ImGui::GetFrameHeight()});
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Drop here to move an entity to the scene root.");
        if (ImGui::BeginDragDropTarget())
        {
            if (const auto* payload = ImGui::AcceptDragDropPayload("REAL_ENTITY"))
            {
                auto child = *static_cast<const EntityId*>(payload->Data);
                if (scene.GetParent(child)) m_Context.dirty |= scene.RemoveParent(child);
            }
            ImGui::EndDragDropTarget();
        }
        drawTree();
        if (m_DeleteTarget && !ImGui::IsPopupOpen("Delete Entity")) ImGui::OpenPopup("Delete Entity");
        if (m_DeleteTarget && ImGui::BeginPopupModal("Delete Entity", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("Delete this entity and all its children?");
            if (ImGui::Button("Delete"))
            {
                m_Context.dirty |= scene.DestroyEntity(*m_DeleteTarget);
                if (m_Context.selected && !scene.FindEntity(*m_Context.selected)) m_Context.selected.reset();
                m_DeleteTarget.reset();
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
            {
                m_DeleteTarget.reset();
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }
    }
}

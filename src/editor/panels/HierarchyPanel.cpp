#include "HierarchyPanel.h"
#include "imgui.h"
#include "misc/cpp/imgui_stdlib.h"

namespace real
{
    HierarchyPanel::HierarchyPanel(EditorContext& context)
        : EditorPanel("Hierarchy"), m_Context(context) {}

    void HierarchyPanel::BeginRename(const Entity& entity)
    {
        m_Context.selected = entity.GetId();
        m_RenameTarget = entity.GetId();
        m_NewName = entity.GetName();
        m_FocusRename = true;
    }

    void HierarchyPanel::DrawNode(EntityId id)
    {
        auto& scene = m_Context.scene;
        auto* entity = scene.FindEntity(id);
        const auto children = scene.GetChildren(id);
        ImGui::PushID(std::to_string(id).c_str());
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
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
        const bool open = ImGui::TreeNodeEx("node", flags, "%s", renaming ? "" : entity->GetName().c_str());

        if (renaming)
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
                    if (scene.SetParent(*static_cast<const EntityId*>(payload->Data), id)) m_ExpandTarget = id;
                ImGui::EndDragDropTarget();
            }
            if (ImGui::BeginPopupContextItem("Actions"))
            {
                if (ImGui::MenuItem("Create Child"))
                {
                    auto child = scene.CreateEntity().GetId();
                    scene.SetParent(child, id);
                    m_ExpandTarget = id;
                    m_Context.selected = child;
                }
                if (ImGui::MenuItem("Rename")) BeginRename(*entity);
                if (ImGui::MenuItem("Remove Parent", nullptr, false, scene.GetParent(id).has_value()))
                    scene.RemoveParent(id);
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
        auto& scene = m_Context.scene;
        if (ImGui::Button("Create Empty Entity"))
            m_Context.selected = scene.CreateEntity().GetId();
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

        ImGui::Selectable("Scene", false);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Drop here to move an entity to the scene root.");
        if (ImGui::BeginDragDropTarget())
        {
            if (const auto* payload = ImGui::AcceptDragDropPayload("REAL_ENTITY"))
                scene.RemoveParent(*static_cast<const EntityId*>(payload->Data));
            ImGui::EndDragDropTarget();
        }
        for (auto id : scene.GetRootEntities()) DrawNode(id);
        if (m_DeleteTarget && !ImGui::IsPopupOpen("Delete Entity")) ImGui::OpenPopup("Delete Entity");
        if (ImGui::BeginPopupModal("Delete Entity", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("Delete this entity and all its children?");
            if (ImGui::Button("Delete"))
            {
                scene.DestroyEntity(*m_DeleteTarget);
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

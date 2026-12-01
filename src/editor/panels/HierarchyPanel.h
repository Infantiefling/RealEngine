#pragma once
#include "EditorPanel.h"
#include "../EditorContext.h"

namespace real
{
    class HierarchyPanel : public EditorPanel
    {
    public:
        explicit HierarchyPanel(EditorContext& context);

    protected:
        void DrawContent() override;

    private:
        EditorContext& m_Context;
        void DrawNode(EntityId id);
        void BeginRename(const Entity& entity);
        std::optional<EntityId> m_DeleteTarget;
        std::optional<EntityId> m_RenameTarget;
        std::string m_NewName;
        bool m_FocusRename = false;
    };
}

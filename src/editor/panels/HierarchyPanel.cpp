#include "HierarchyPanel.h"
#include "imgui.h"

namespace real
{
    HierarchyPanel::HierarchyPanel() : EditorPanel("Hierarchy") {}

    void HierarchyPanel::DrawContent()
    {
        ImGui::Text("Hierarchy");
        ImGui::Button("Create Empty Entity");
    }
}

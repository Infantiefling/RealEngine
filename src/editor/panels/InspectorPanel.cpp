#include "InspectorPanel.h"
#include "imgui.h"

namespace real
{
    InspectorPanel::InspectorPanel() : EditorPanel("Inspector") {}

    void InspectorPanel::DrawContent()
    {
        ImGui::TextDisabled("No entity selected");
    }
}

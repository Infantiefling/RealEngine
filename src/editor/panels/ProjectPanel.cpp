#include "ProjectPanel.h"
#include "imgui.h"

namespace real
{
    ProjectPanel::ProjectPanel() : EditorPanel("Project") {}

    void ProjectPanel::DrawContent()
    {
        ImGui::TextDisabled("No assets to display");
    }
}

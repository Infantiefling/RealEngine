#include "ConsolePanel.h"
#include "imgui.h"

namespace real
{
    ConsolePanel::ConsolePanel() : EditorPanel("Console") {}

    void ConsolePanel::DrawContent()
    {
        ImGui::TextDisabled("No events to display");
    }
}

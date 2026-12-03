#include "ConsolePanel.h"
#include "imgui.h"

namespace real
{
    ConsolePanel::ConsolePanel(const EditorContext& context) : EditorPanel("Console"), m_Context(context) {}

    void ConsolePanel::DrawContent()
    {
        if (m_Context.messages.empty()) ImGui::TextDisabled("No events to display");
        for (const auto& message : m_Context.messages) ImGui::TextWrapped("%s",message.c_str());
    }
}

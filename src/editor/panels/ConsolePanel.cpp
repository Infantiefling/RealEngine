#include "ConsolePanel.h"
#include "editor/EditorStyle.h"
#include "imgui.h"

namespace real
{
    ConsolePanel::ConsolePanel(const EditorContext& context) : EditorPanel("Console"), m_Context(context) {}

    void ConsolePanel::DrawContent()
    {
        if (m_Context.messages.empty()) ImGui::TextDisabled("No events to display");
        for (const auto& message : m_Context.messages)
        {
            const bool failure = message.starts_with("Open failed:") || message.starts_with("Save failed:")
                || message.starts_with("Load scene:") || message.find("] On") != std::string::npos;
            const auto tint = failure ? EditorStyle::error : EditorStyle::accent;
            const auto origin = ImGui::GetCursorScreenPos();
            ImGui::Indent(ImGui::GetStyle().FramePadding.x);
            ImGui::TextWrapped("%s", message.c_str());
            ImGui::Unindent(ImGui::GetStyle().FramePadding.x);
            ImGui::GetWindowDrawList()->AddLine(origin, {origin.x, ImGui::GetItemRectMax().y},
                ImGui::GetColorU32(tint), 2);
        }
    }
}

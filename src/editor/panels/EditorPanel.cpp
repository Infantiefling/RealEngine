#include "EditorPanel.h"
#include "imgui.h"


namespace real
{
EditorPanel::EditorPanel(const std::string& name) : m_Name(name) {}

const std::string& EditorPanel::GetName() const
{
    return m_Name;
}

void EditorPanel::Shutdown() {}
void EditorPanel::Init() {}

void EditorPanel::ResetInteraction() {}

void EditorPanel::Render(bool readOnly)
{
    if (ImGui::Begin(m_Name.c_str()))
    {
        ImGui::BeginDisabled(readOnly);
        DrawContent();
        ImGui::EndDisabled();
    }
    ImGui::End();
}
}

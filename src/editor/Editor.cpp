#include "Editor.h"

#include "panels/ConsolePanel.h"
#include "panels/HierarchyPanel.h"
#include "panels/InspectorPanel.h"
#include "panels/ProjectPanel.h"
#include "panels/ViewportPanel.h"

#include "imgui.h"
#include "imgui_internal.h"
#include <cstdlib>

namespace real
{
    Editor::Editor(Scene& scene) : m_Context{scene, std::nullopt},
        m_Resources(ResourceManager::FindAssetRoot()) {}

    void Editor::Init()
    {
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#if defined(_WIN32)
        // Пути приходят в UTF-8. Добавляем системные глифы к уже выбранному шрифту.
        wchar_t* windowsDir = nullptr;
        size_t length = 0;
        if (_wdupenv_s(&windowsDir, &length, L"SystemRoot") == 0 && windowsDir)
        {
            auto path = std::filesystem::path(windowsDir) / "Fonts" / "segoeui.ttf";
            std::free(windowsDir);
            std::error_code error;
            if (std::filesystem::is_regular_file(path,error))
            {
                auto bytes = path.u8string();
                std::string filename(bytes.begin(),bytes.end());
                ImFontConfig config;
                config.MergeMode = true;
                auto* atlas = ImGui::GetIO().Fonts;
                config.DstFont = atlas->Fonts[0];
                atlas->AddFontFromFileTTF(filename.c_str(),config.DstFont->LegacySize,&config);
            }
        }
#endif
        ImGui::StyleColorsDark();
        ImGui::GetStyle().FrameRounding = 3.0f;

        m_Panels.emplace_back(std::make_unique<HierarchyPanel>(m_Context));
        m_Panels.emplace_back(std::make_unique<ViewportPanel>(m_Context, m_Resources));
        m_Panels.emplace_back(std::make_unique<InspectorPanel>(m_Context));
        m_Panels.emplace_back(std::make_unique<ProjectPanel>(m_Resources));
        m_Panels.emplace_back(std::make_unique<ConsolePanel>());
        for (const auto& panel : m_Panels)
        {
            panel->Init();
        }
    }

    void Editor::Render()
    {
        const auto* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);
        ImGui::SetNextWindowViewport(viewport->ID);

        constexpr auto hostFlags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking
            | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
            | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus
            | ImGuiWindowFlags_NoNavFocus;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 4.0f));
        ImGui::Begin("RealEngine Workspace", nullptr, hostFlags);
        ImGui::PopStyleVar(3);

        DrawMenuBar();
        DrawToolbar();

        const auto dockspaceId = ImGui::GetID("EditorDockSpace");
        const auto dockspaceSize = ImGui::GetContentRegionAvail();
        // К первому кадру ImGui уже загружены сохраненные узлы из ini-файла
        if (m_ResetLayout || ImGui::DockBuilderGetNode(dockspaceId) == nullptr)
        {
            BuildDefaultLayout(dockspaceId, dockspaceSize.x, dockspaceSize.y);
            m_ResetLayout = false;
        }
        ImGui::DockSpace(dockspaceId);
        ImGui::End();

        for (const auto& panel : m_Panels)
        {
            panel->Render();
        }
    }

    void Editor::Shutdown()
    {
        for (auto panel = m_Panels.rbegin(); panel != m_Panels.rend(); ++panel)
        {
            (*panel)->Shutdown();
        }
        m_Panels.clear();
        m_Resources.Clear();
        m_IsPlaying = false;
    }

    void Editor::DrawMenuBar()
    {
        if (!ImGui::BeginMenuBar())
        {
            return;
        }

        if (ImGui::BeginMenu("File"))
        {
            ImGui::MenuItem("New Scene", nullptr, false, false);
            ImGui::MenuItem("Open Scene", nullptr, false, false);
            ImGui::MenuItem("Save Scene", nullptr, false, false);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Edit"))
        {
            ImGui::MenuItem("Undo", nullptr, false, false);
            ImGui::MenuItem("Redo", nullptr, false, false);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View"))
        {
            for (const auto& panel : m_Panels)
            {
                const auto* name = panel->GetName().c_str();
                if (ImGui::MenuItem(name))
                {
                    ImGui::SetWindowFocus(name);
                }
            }
            ImGui::Separator();
            m_ResetLayout = ImGui::MenuItem("Reset Layout");
            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }

    void Editor::DrawToolbar()
    {
        constexpr float buttonWidth = 64.0f;
        const float toolbarWidth = 2.0f * buttonWidth + ImGui::GetStyle().ItemSpacing.x;
        const float offset = (ImGui::GetContentRegionAvail().x - toolbarWidth) * 0.5f;
        if (offset > 0.0f)
        {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + offset);
        }

        ImGui::BeginDisabled(m_IsPlaying);
        if (ImGui::Button("Play", ImVec2(buttonWidth, 0.0f)))
        {
            m_IsPlaying = true;
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        ImGui::BeginDisabled(!m_IsPlaying);
        if (ImGui::Button("Stop", ImVec2(buttonWidth, 0.0f)))
        {
            m_IsPlaying = false;
        }
        ImGui::EndDisabled();
        ImGui::Separator();
    }

    void Editor::BuildDefaultLayout(unsigned int dockspaceId, float width, float height)
    {
        ImGui::DockBuilderRemoveNode(dockspaceId);
        ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspaceId, ImVec2(width, height));

        auto centerId = dockspaceId;
        const auto bottomId = ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Down, 0.28f,
            nullptr, &centerId);
        const auto leftId = ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Left, 0.20f,
            nullptr, &centerId);
        const auto rightId = ImGui::DockBuilderSplitNode(centerId, ImGuiDir_Right, 0.25f,
            nullptr, &centerId);

        ImGui::DockBuilderDockWindow("Hierarchy", leftId);
        ImGui::DockBuilderDockWindow("Viewport", centerId);
        ImGui::DockBuilderDockWindow("Inspector", rightId);
        ImGui::DockBuilderDockWindow("Project", bottomId);
        ImGui::DockBuilderDockWindow("Console", bottomId);
        ImGui::DockBuilderFinish(dockspaceId);
    }
}

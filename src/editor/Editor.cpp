#include "Editor.h"

#include "panels/ConsolePanel.h"
#include "panels/GamePanel.h"
#include "panels/HierarchyPanel.h"
#include "panels/InspectorPanel.h"
#include "panels/ProjectPanel.h"
#include "panels/ViewportPanel.h"

#include "imgui.h"
#include "imgui_internal.h"
#include <cstdlib>

namespace real
{
    Editor::Editor(SceneSession& session) : m_Context{session},
        m_Resources(ResourceManager::FindAssetRoot()) {}

    void Editor::Init()
    {
        m_Context.session.SetAssetRoot(m_Resources.GetRoot());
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
        m_Panels.emplace_back(std::make_unique<ProjectPanel>(m_Resources,m_Context));
        m_Panels.emplace_back(std::make_unique<ConsolePanel>(m_Context));
        m_Panels.emplace_back(std::make_unique<GamePanel>(m_Context,m_Resources));
        for (const auto& panel : m_Panels)
        {
            panel->Init();
        }
    }

    const InputFrame& Editor::GetGameInput() const { return m_Context.gameInput; }

    void Editor::Render()
    {
        m_Context.gameInput = {};
        for (auto& message : m_Context.session.TakeMessages()) m_Context.messages.push_back(std::move(message));
        if (m_Generation != m_Context.session.GetGeneration())
        {
            m_Generation = m_Context.session.GetGeneration();
            m_Context.selected.reset();
        }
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

        if (m_CloseRequested)
        {
            m_CloseRequested = false;
            if (ImGui::GetCurrentContext()->OpenPopupStack.Size > 0)
            {
                ImGui::ClosePopupToLevel(0,false);
                ResetInteraction();
            }
            BeginAction(Action::Close);
        }
        else if (!m_Context.openRequest.empty())
        {
            m_OpenPath.swap(m_Context.openRequest);
            m_Context.openRequest.clear();
            BeginAction(Action::Open);
        }
        DrawMenuBar();
        DrawFileDialog();
        DrawToolbar();

        const auto dockspaceId = ImGui::GetID("EditorDockSpace");
        const auto dockspaceSize = ImGui::GetContentRegionAvail();
        // К первому кадру ImGui уже загружены сохраненные узлы из ini-файла
        if (m_ResetLayout || ImGui::DockBuilderGetNode(dockspaceId) == nullptr)
        {
            BuildDefaultLayout(dockspaceId, dockspaceSize.x, dockspaceSize.y);
            m_ResetLayout = false;
        }
        if (m_CheckGameDock)
        {
            if (!ImGui::FindWindowSettingsByID(ImHashStr("Game")))
            {
                auto* node = ImGui::DockBuilderGetCentralNode(dockspaceId);
                if (auto* view = ImGui::FindWindowSettingsByID(ImHashStr("Viewport")); view && view->DockId)
                    node = ImGui::DockBuilderGetNode(view->DockId);
                if (node) ImGui::DockBuilderDockWindow("Game",node->ID);
            }
            m_CheckGameDock = false;
        }
        ImGui::DockSpace(dockspaceId);
        ImGui::End();

        for (const auto& panel : m_Panels)
        {
            const auto& name = panel->GetName();
            panel->Render(m_Context.session.IsPlaying() && (name=="Inspector" || name=="Viewport"));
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
        m_Context.session.Stop();
    }

    void Editor::DrawMenuBar()
    {
        if (!ImGui::BeginMenuBar())
        {
            return;
        }

        bool fileEnabled = !m_Context.session.IsPlaying() && m_Dialog == Dialog::None;
        if (fileEnabled && !ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup))
        {
            if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N,ImGuiInputFlags_RouteGlobal)) BeginAction(Action::New);
            if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O,ImGuiInputFlags_RouteGlobal)) OpenPicker();
            if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S,ImGuiInputFlags_RouteGlobal)) BeginSave(false);
            if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S,ImGuiInputFlags_RouteGlobal)) BeginSave(true);
        }
        if (ImGui::BeginMenu("File", fileEnabled))
        {
            if (ImGui::MenuItem("New Scene","Ctrl+N")) BeginAction(Action::New);
            if (ImGui::MenuItem("Open Scene","Ctrl+O")) OpenPicker();
            if (ImGui::MenuItem("Save Scene","Ctrl+S")) BeginSave(false);
            if (ImGui::MenuItem("Save Scene As","Ctrl+Shift+S")) BeginSave(true);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Edit"))
        {
            ImGui::MenuItem("Undo", nullptr, false, false);
            ImGui::MenuItem("Redo", nullptr, false, false);
            if (auto* physics = m_Context.session.GetPhysics())
            {
                auto gravity = physics->GetGravity();
                float axes[]{gravity.x,gravity.y};
                if (ImGui::DragFloat2("Runtime gravity",axes,1.0f))
                    physics->SetGravity({axes[0],axes[1]});
            }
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

        auto title = m_Path.filename().u8string();
        ImGui::TextDisabled("%s%s", title.empty() ? "Untitled" : std::string(title.begin(),title.end()).c_str(),
            m_Context.dirty ? " *" : "");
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

        ImGui::BeginDisabled(m_Context.session.IsPlaying());
        if (ImGui::Button("Play", ImVec2(buttonWidth, 0.0f)))
        {
            m_Context.session.Start();
            ResetInteraction();
            ImGui::SetWindowFocus("Game");
        }
        ImGui::EndDisabled();

        ImGui::SameLine();
        ImGui::BeginDisabled(!m_Context.session.IsPlaying());
        if (ImGui::Button("Stop", ImVec2(buttonWidth, 0.0f)))
        {
            m_Context.session.Stop();
            ResetInteraction();
            ImGui::SetWindowFocus("Viewport");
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
        ImGui::DockBuilderDockWindow("Game", centerId);
        ImGui::DockBuilderDockWindow("Inspector", rightId);
        ImGui::DockBuilderDockWindow("Project", bottomId);
        ImGui::DockBuilderDockWindow("Console", bottomId);
        ImGui::DockBuilderFinish(dockspaceId);
    }
}

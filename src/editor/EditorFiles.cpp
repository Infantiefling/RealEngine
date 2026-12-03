#include "Editor.h"
#include "serialization/SceneSerializer.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "misc/cpp/imgui_stdlib.h"
#include <algorithm>

namespace real
{
    namespace fs = std::filesystem;

    static std::string Utf8(const fs::path& path)
    {
        auto text = path.generic_u8string();
        return {text.begin(),text.end()};
    }

    bool Editor::ShouldClose() const { return m_ShouldClose; }

    void Editor::RequestClose() { m_CloseRequested = true; }

    void Editor::ResetInteraction()
    {
        m_Context.selected.reset();
        m_Context.openRequest.clear();
        for (auto& panel : m_Panels) panel->ResetInteraction();
        ImGui::ClearActiveID();
        ImGui::ClearDragDrop();
    }

    void Editor::FileError(std::string message)
    {
        m_Error = std::move(message);
        m_Context.messages.push_back(m_Error);
        m_Dialog = Dialog::Error;
        m_Pending = Action::None;
    }

    void Editor::BeginAction(Action action)
    {
        m_Pending = action;
        if (m_Context.dirty) m_Dialog = Dialog::Unsaved;
        else FinishAction();
    }

    void Editor::FinishAction()
    {
        const auto action = m_Pending;
        m_Pending = Action::None;
        m_Dialog = Dialog::None;
        if (action == Action::None) return;
        if (action == Action::Close) { m_ShouldClose = true; return; }

        auto& scene = m_Context.session.GetEditScene();
        if (action == Action::Open)
        {
            auto error = SceneSerializer::Load(scene,m_OpenPath);
            if (!error.empty()) { FileError("Open failed: " + error); return; }
            m_Path = m_OpenPath;
            m_Context.messages.push_back("Opened " + Utf8(m_Path.filename()));
        }
        else
        {
            Scene empty;
            scene.Swap(empty);
            m_Path.clear();
            m_Context.messages.push_back("New scene");
        }
        ResetInteraction();
        m_Context.dirty = false;
    }

    void Editor::OpenPicker()
    {
        m_Filename = "scenes/";
        m_Dialog = Dialog::Open;
    }

    void Editor::BeginSave(bool saveAs)
    {
        if (m_Context.session.IsPlaying()) return;
        if (saveAs || m_Path.empty())
        {
            m_Filename = m_Path.empty() ? "scenes/Untitled.scene.json" :
                Utf8(m_Path.lexically_relative(m_Resources.GetRoot()));
            m_Dialog = Dialog::SaveAs;
        }
        else SaveTo(m_Path);
    }

    void Editor::SaveTo(const fs::path& path)
    {
        std::error_code ec;
        fs::create_directories(path.parent_path(),ec);
        auto error = ec ? ec.message() : SceneSerializer::Save(m_Context.session.GetEditScene(),path);
        if (!error.empty()) { FileError("Save failed: " + error); return; }
        m_Path = path;
        m_Context.messages.push_back("Saved " + Utf8(m_Path.filename()));
        m_Context.dirty = false;
        FinishAction();
    }

    void Editor::DrawFileDialog()
    {
        if (m_Dialog == Dialog::None) return;
        constexpr auto title = "Scene files";
        if (!ImGui::IsPopupOpen(title)) ImGui::OpenPopup(title);
        if (!ImGui::BeginPopupModal(title,nullptr,ImGuiWindowFlags_AlwaysAutoResize)) return;
        if (m_Dialog == Dialog::Error)
        {
            ImGui::TextWrapped("%s",m_Error.c_str());
            if (ImGui::Button("OK")) m_Dialog = Dialog::None;
        }
        else if (m_Dialog == Dialog::Unsaved)
        {
            ImGui::TextUnformatted("Save changes to the current scene?");
            if (ImGui::Button("Save"))
            {
                if (m_Pending == Action::Close && m_Context.session.IsPlaying())
                {
                    m_Context.session.Stop();
                    ResetInteraction();
                }
                BeginSave(false);
            }
            ImGui::SameLine();
            if (ImGui::Button("Discard")) FinishAction();
        }
        else if (m_Dialog == Dialog::Replace)
        {
            ImGui::TextWrapped("Replace %s?",Utf8(m_SavePath.filename()).c_str());
            if (ImGui::Button("Replace")) SaveTo(m_SavePath);
        }
        else
        {
            const bool opening = m_Dialog == Dialog::Open;
            const auto& root = m_Resources.GetRoot();
            ImGui::TextUnformatted(opening ? "Open scene" : "Save scene as");
            ImGui::SetNextItemWidth(350);
            bool enter = ImGui::InputText("Path in assets",&m_Filename,ImGuiInputTextFlags_EnterReturnsTrue);
            if (opening && ImGui::BeginListBox("Scenes"))
            {
                std::error_code ec;
                std::vector<std::string> names;
                for (fs::directory_iterator it(root/"scenes",ec),end; !ec && it!=end; it.increment(ec))
                {
                    if (!it->is_regular_file(ec)) continue;
                    auto name = Utf8(it->path().filename());
                    if (name.ends_with(".scene.json")) names.push_back(name);
                }
                std::sort(names.begin(),names.end());
                for (const auto& name : names)
                    if (ImGui::Selectable(name.c_str())) m_Filename = "scenes/" + name;
                ImGui::EndListBox();
            }
            if (ImGui::Button(opening ? "Open" : "Save as") || enter)
            {
                try
                {
                    fs::path relative(std::u8string(m_Filename.begin(),m_Filename.end()));
                    if (relative.has_root_path() || relative.filename().empty())
                        throw std::runtime_error("Enter a scene filename relative to assets.");
                    if (!m_Filename.ends_with(".scene.json")) relative += ".scene.json";
                    auto path = fs::weakly_canonical(root/relative);
                    auto check = path.lexically_relative(root);
                    if (check.empty() || *check.begin()=="..") throw std::runtime_error("Choose a file inside assets.");
                    if (opening) { m_OpenPath = path; BeginAction(Action::Open); }
                    else if (path != m_Path && fs::exists(path)) { m_SavePath = path; m_Dialog = Dialog::Replace; }
                    else SaveTo(path);
                }
                catch (const std::exception& e) { FileError(e.what()); }
            }
        }
        if (m_Dialog != Dialog::None && m_Dialog != Dialog::Error)
        {
            ImGui::SameLine();
            if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape))
            {
                m_Pending = Action::None;
                m_Dialog = Dialog::None;
            }
        }
        if (m_Dialog == Dialog::None) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

#include "ProjectPanel.h"
#include "imgui.h"
#include <algorithm>
#include <vector>

namespace real
{
    namespace fs = std::filesystem;
    static std::string Utf8(const fs::path& path)
    {
        auto bytes = path.generic_u8string();
        return {bytes.begin(),bytes.end()};
    }

    ProjectPanel::ProjectPanel(ResourceManager& resources, EditorContext& context)
        : EditorPanel("Project"), m_Resources(resources), m_Context(context) {}

    void ProjectPanel::DrawContent()
    {
        auto root = m_Resources.GetRoot();
        if (!m_Folder.empty())
        {
            if (ImGui::Button("Up")) m_Folder = m_Folder.parent_path();
            ImGui::SameLine();
        }
        ImGui::TextUnformatted(Utf8(fs::path("assets") / m_Folder).c_str());
        if (ImGui::Button("Copy Folder Path"))
            ImGui::SetClipboardText(Utf8(root / m_Folder).c_str());
        ImGui::SameLine();
        if (ImGui::Button("Reload Textures")) m_Resources.Clear();
        ImGui::TextDisabled("Copy images into this folder, then drag one to Texture Path.");

        std::vector<fs::path> folders, files;
        std::error_code error;
        auto directory = fs::weakly_canonical(root / m_Folder,error);
        auto relative = directory.lexically_relative(root);
        if (error || relative.empty() || *relative.begin() == "..") { m_Folder.clear(); return; }
        for (fs::directory_iterator it(directory,error), end; !error && it != end; it.increment(error))
        {
            auto name = it->path().filename();
            if (name == ".gitkeep" || it->is_symlink(error)) continue;
            if (it->is_directory(error)) folders.push_back(name);
            else if (it->is_regular_file(error)) files.push_back(name);
        }
        if (error) ImGui::TextDisabled("Folder unavailable");
        std::sort(folders.begin(),folders.end());
        std::sort(files.begin(),files.end());
        for (auto& name : folders)
        {
            if (ImGui::Selectable((Utf8(name)+"/").c_str())) { m_Folder /= name; return; }
        }
        for (auto& name : files)
        {
            auto path = Utf8(m_Folder / name);
            if (ImGui::Selectable(Utf8(name).c_str(),false,ImGuiSelectableFlags_AllowDoubleClick) &&
                ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && path.ends_with(".scene.json") &&
                !m_Context.session.IsPlaying()) m_Context.openRequest = root / m_Folder / name;
            if (IsFileExtension(path.c_str(),".png;.jpg;.jpeg;.bmp;.tga;.gif;.qoi;.psd;.hdr;.pic;.pnm")
                && ImGui::BeginDragDropSource())
            {
                ImGui::SetDragDropPayload("REAL_TEXTURE",path.c_str(),path.size()+1);
                ImGui::TextUnformatted(path.c_str());
                ImGui::EndDragDropSource();
            }
        }
    }
}

#include "ProjectPanel.h"
#include "editor/EditorStyle.h"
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
        using namespace EditorStyle;
        ImGui::BeginDisabled(m_Folder.empty());
        if (ImGui::Button("Up")) m_Folder = m_Folder.parent_path();
        ImGui::EndDisabled();
        const auto placeNext = [](const char* label)
        {
            const auto& style = ImGui::GetStyle();
            if (ImGui::GetContentRegionAvail().x + ImGui::GetCursorScreenPos().x >=
                ImGui::GetItemRectMax().x + style.ItemSpacing.x + ImGui::CalcTextSize(label).x + 2 * style.FramePadding.x)
                ImGui::SameLine();
        };
        placeNext("Copy Folder Path");
        if (ImGui::Button("Copy Folder Path"))
            ImGui::SetClipboardText(Utf8(root / m_Folder).c_str());
        placeNext("Reload Textures");
        if (ImGui::Button("Reload Textures")) m_Resources.Clear();
        const auto pathLabel = Utf8(fs::path("assets") / m_Folder);
        ImGui::PushStyleColor(ImGuiCol_Text, accent);
        ImGui::TextWrapped("%s", pathLabel.c_str());
        ImGui::PopStyleColor();
        ImGui::Separator();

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
            if (FileRow(Utf8(name).c_str(), Icon::Folder, warning)) { m_Folder /= name; return; }
        }
        for (auto& name : files)
        {
            auto path = Utf8(m_Folder / name);
            const bool scene = path.ends_with(".scene.json");
            const bool image = IsFileExtension(path.c_str(), ".png;.jpg;.jpeg;.bmp;.tga;.gif;.qoi;.psd;.hdr;.pic;.pnm");
            const auto icon = scene ? Icon::Scene : (image ? Icon::Image : Icon::File);
            const auto tint = scene ? accent : (image ? success : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            if (FileRow(Utf8(name).c_str(), icon, tint, ImGuiSelectableFlags_AllowDoubleClick) &&
                ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && scene &&
                !m_Context.session.IsPlaying()) m_Context.openRequest = root / m_Folder / name;
            if (image && ImGui::IsItemHovered()) ImGui::SetTooltip("%s\nDrag to Texture Path.", Utf8(name).c_str());
            if (image && ImGui::BeginDragDropSource())
            {
                ImGui::SetDragDropPayload("REAL_TEXTURE",path.c_str(),path.size()+1);
                ImGui::TextUnformatted(path.c_str());
                ImGui::EndDragDropSource();
            }
        }
    }
}

#include "EditorStyle.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

namespace real::EditorStyle
{
    ImVec4 Tint(Color color)
    {
        return {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
    }

    static ImFont* LoadFont(ImFontAtlas& atlas)
    {
#if defined(_WIN32)
        // Используем путь в UTF-16 для каталогов за пределами системной кодировки Windows.
        std::wstring executable(32768, L'\0');
        const auto length = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
        if (length == 0 || length == executable.size()) return nullptr;
        executable.resize(length);
        const auto directory = std::filesystem::path(executable).parent_path();
#else
        const auto directory = std::filesystem::path(GetApplicationDirectory());
#endif
        const auto path = directory / "editor-fonts" / "NotoSans-Regular.ttf";
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        const auto size = file.tellg();
        if (size <= 0 || size > 8 * 1024 * 1024) return nullptr;

        auto* data = ImGui::MemAlloc(static_cast<size_t>(size));
        file.seekg(0);
        if (!file.read(static_cast<char*>(data), size))
        {
            ImGui::MemFree(data);
            return nullptr;
        }
        // ImGui 1.92 подгружает глифы по мере использования и владеет этим буфером.
        ImFontConfig config;
        config.Flags |= ImFontFlags_NoLoadError;
        return atlas.AddFontFromMemoryTTF(data, static_cast<int>(size), 15.0f, &config);
    }

    void Apply()
    {
        auto& io = ImGui::GetIO();
        io.FontDefault = LoadFont(*io.Fonts);
        if (!io.FontDefault) io.FontDefault = io.Fonts->AddFontDefaultVector();

        ImGui::StyleColorsDark();
        auto& style = ImGui::GetStyle();
        style.FontSizeBase = 15.0f;
        style.WindowPadding = {10, 9};
        style.FramePadding = {8, 4};
        style.ItemSpacing = {7, 6};
        style.ItemInnerSpacing = {5, 4};
        style.CellPadding = {5, 3};
        style.IndentSpacing = 17;
        style.ScrollbarSize = 12;
        style.GrabMinSize = 9;
        style.WindowRounding = 5;
        style.ChildRounding = 5;
        style.PopupRounding = 6;
        style.FrameRounding = 4;
        style.GrabRounding = 4;
        style.ScrollbarRounding = 5;
        style.TabRounding = 4;
        style.DockingSeparatorSize = 3;
        style.DisabledAlpha = 0.62f;

        auto& colors = style.Colors;
        const auto panel = Tint({29, 34, 41, 255});
        const auto surface = Tint({40, 47, 57, 255});
        const auto raised = Tint({51, 61, 74, 255});
        const auto selected = Tint({46, 75, 105, 255});
        const auto pressed = Tint({54, 91, 128, 255});
        const auto border = Tint({53, 63, 76, 255});
        colors[ImGuiCol_Text] = Tint({230, 235, 242, 255});
        colors[ImGuiCol_TextDisabled] = Tint({153, 165, 181, 255});
        colors[ImGuiCol_WindowBg] = panel;
        colors[ImGuiCol_ChildBg] = Tint({33, 39, 47, 255});
        colors[ImGuiCol_PopupBg] = Tint({36, 43, 52, 255});
        colors[ImGuiCol_Border] = border;
        colors[ImGuiCol_BorderShadow] = {};
        colors[ImGuiCol_TitleBg] = colors[ImGuiCol_TitleBgCollapsed] = Tint(canvas);
        colors[ImGuiCol_TitleBgActive] = surface;
        colors[ImGuiCol_MenuBarBg] = Tint({35, 41, 50, 255});
        colors[ImGuiCol_FrameBg] = colors[ImGuiCol_Button] = surface;
        colors[ImGuiCol_FrameBgHovered] = colors[ImGuiCol_ButtonHovered] = raised;
        colors[ImGuiCol_FrameBgActive] = colors[ImGuiCol_ButtonActive] = pressed;
        colors[ImGuiCol_Header] = selected;
        colors[ImGuiCol_HeaderHovered] = raised;
        colors[ImGuiCol_HeaderActive] = pressed;
        colors[ImGuiCol_CheckMark] = colors[ImGuiCol_SliderGrabActive] = accent;
        colors[ImGuiCol_SliderGrab] = Tint({110, 150, 193, 255});
        colors[ImGuiCol_ScrollbarBg] = panel;
        colors[ImGuiCol_ScrollbarGrab] = border;
        colors[ImGuiCol_ScrollbarGrabHovered] = raised;
        colors[ImGuiCol_ScrollbarGrabActive] = pressed;
        colors[ImGuiCol_Separator] = border;
        colors[ImGuiCol_SeparatorHovered] = colors[ImGuiCol_ResizeGripHovered] = selected;
        colors[ImGuiCol_SeparatorActive] = colors[ImGuiCol_ResizeGripActive] = accent;
        colors[ImGuiCol_ResizeGrip] = border;
        colors[ImGuiCol_Tab] = colors[ImGuiCol_TabDimmed] = Tint(canvas);
        colors[ImGuiCol_TabHovered] = raised;
        colors[ImGuiCol_TabSelected] = surface;
        colors[ImGuiCol_TabSelectedOverline] = accent;
        colors[ImGuiCol_TabDimmedSelected] = panel;
        colors[ImGuiCol_TabDimmedSelectedOverline] = border;
        colors[ImGuiCol_DockingEmptyBg] = Tint(canvas);
        colors[ImGuiCol_DockingPreview] = {accent.x, accent.y, accent.z, 0.55f};
        colors[ImGuiCol_TextSelectedBg] = selected;
        colors[ImGuiCol_InputTextCursor] = accent;
        colors[ImGuiCol_NavCursor] = accent;
        colors[ImGuiCol_DragDropTarget] = warning;
        colors[ImGuiCol_ModalWindowDimBg] = {0.05f, 0.07f, 0.10f, 0.72f};

#if defined(_WIN32)
        // В оконном режиме Windows raylib передаёт координаты в пикселях.
        const float scale = std::clamp(GetWindowScaleDPI().y, 1.0f, 2.0f);
        style.ScaleAllSizes(scale);
        style.FontScaleDpi = scale;
#endif
    }

    static void DrawIcon(Icon icon, ImVec2 origin, float size, ImVec4 tint)
    {
        auto* draw = ImGui::GetWindowDrawList();
        const auto color = ImGui::GetColorU32(tint);
        const float stroke = std::max(1.0f, size / 10.0f);
        const auto point = [=](float x, float y) { return ImVec2{origin.x + size*x, origin.y + size*y}; };
        const auto line = [&](float x1, float y1, float x2, float y2)
        {
            draw->AddLine(point(x1,y1), point(x2,y2), color, stroke);
        };
        switch (icon)
        {
        case Icon::Play:
            draw->AddTriangleFilled(point(0.23f,0.12f), point(0.88f,0.50f), point(0.23f,0.88f), color);
            break;
        case Icon::Stop:
            draw->AddRectFilled(point(0.21f,0.21f), point(0.79f,0.79f), color, 1);
            break;
        case Icon::Add:
            line(0.18f,0.50f,0.82f,0.50f);
            line(0.50f,0.18f,0.50f,0.82f);
            break;
        case Icon::Folder:
            draw->AddRect(point(0.08f,0.29f), point(0.92f,0.82f), color, 2, 0, stroke);
            line(0.15f,0.15f,0.49f,0.15f);
            break;
        case Icon::File:
        case Icon::Image:
            draw->AddRect(point(0.17f,0.12f), point(0.83f,0.88f), color, 2, 0, stroke);
            if (icon == Icon::Image)
            {
                line(0.24f,0.71f,0.47f,0.43f);
                line(0.47f,0.43f,0.76f,0.71f);
            }
            else line(0.35f,0.50f,0.65f,0.50f);
            break;
        case Icon::Scene:
            draw->AddQuad(point(0.5f,0.08f), point(0.92f,0.5f), point(0.5f,0.92f), point(0.08f,0.5f), color, stroke);
            break;
        case Icon::Move:
            line(0.13f,0.5f,0.87f,0.5f);
            line(0.5f,0.13f,0.5f,0.87f);
            line(0.33f,0.30f,0.5f,0.13f);
            line(0.5f,0.13f,0.67f,0.30f);
            line(0.70f,0.33f,0.87f,0.5f);
            line(0.87f,0.5f,0.70f,0.67f);
            break;
        case Icon::Rotate:
            draw->PathArcTo(point(0.5f,0.5f), size*0.36f, 0.25f, 5.4f);
            draw->PathStroke(color, 0, stroke);
            line(0.72f,0.20f,0.87f,0.16f);
            line(0.72f,0.20f,0.71f,0.05f);
            break;
        case Icon::Scale:
            line(0.26f,0.74f,0.74f,0.26f);
            draw->AddRectFilled(point(0.10f,0.62f), point(0.38f,0.90f), color, 1);
            draw->AddRectFilled(point(0.62f,0.10f), point(0.90f,0.38f), color, 1);
            break;
        }
    }

    static float IconSize() { return ImGui::GetFontSize() * 0.86f; }

    float ButtonWidth(const char* label)
    {
        const auto& style = ImGui::GetStyle();
        return IconSize() + style.ItemInnerSpacing.x + ImGui::CalcTextSize(label).x + 2 * style.FramePadding.x;
    }

    bool IconButton(const char* label, Icon icon, float width, bool selected)
    {
        const auto& style = ImGui::GetStyle();
        const auto size = IconSize();
        const auto gap = style.ItemInnerSpacing.x;
        const auto textWidth = ImGui::CalcTextSize(label).x;
        if (width == 0) width = ButtonWidth(label);
        if (selected) ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[ImGuiCol_Header]);
        ImGui::PushID(label);
        const bool pressed = ImGui::Button("##Action", {width, 0});
        ImGui::PopID();
        if (selected) ImGui::PopStyleColor();
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        const float x = min.x + std::max(style.FramePadding.x, (width - size - gap - textWidth) * 0.5f);
        const float center = (min.y + max.y) * 0.5f;
        auto* draw = ImGui::GetWindowDrawList();
        draw->PushClipRect(min,max,true);
        const auto tint = style.Colors[ImGuiCol_Text];
        DrawIcon(icon, {x, center - size * 0.5f}, size, tint);
        draw->AddText({x + size + gap, center - ImGui::GetFontSize() * 0.5f}, ImGui::GetColorU32(tint), label);
        draw->PopClipRect();
        return pressed;
    }

    bool FileRow(const char* name, Icon icon, ImVec4 tint, ImGuiSelectableFlags flags)
    {
        const auto size = IconSize();
        const auto padding = ImGui::GetStyle().FramePadding;
        const auto origin = ImGui::GetCursorScreenPos();
        const float height = ImGui::GetTextLineHeight() + padding.y;
        // Имя файла может содержать ##. Оно выводится отдельно от ID виджета.
        ImGui::PushID(name, name + std::char_traits<char>::length(name));
        const bool pressed = ImGui::Selectable("##File", false, flags, {0, height});
        ImGui::PopID();
        const float center = origin.y + height * 0.5f;
        DrawIcon(icon, {origin.x + padding.x, center - size * 0.5f}, size, tint);
        ImGui::GetWindowDrawList()->AddText({origin.x + padding.x + size + ImGui::GetStyle().ItemInnerSpacing.x,
            center - ImGui::GetFontSize() * 0.5f}, ImGui::GetColorU32(ImGuiCol_Text), name);
        if (ImGui::GetItemRectMax().x < origin.x + padding.x + size + ImGui::GetStyle().ItemInnerSpacing.x
            + ImGui::CalcTextSize(name, nullptr, false).x && ImGui::IsItemHovered())
            ImGui::SetTooltip("%s", name);
        return pressed;
    }
}

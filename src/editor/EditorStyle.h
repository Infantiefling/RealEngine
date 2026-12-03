#pragma once

#include "imgui.h"
#include "raylib.h"

namespace real::EditorStyle
{
    enum class Icon { Play, Stop, Add, Folder, File, Scene, Image, Move, Rotate, Scale };

    inline constexpr ImVec4 accent{0.46f, 0.73f, 1.0f, 1.0f};
    inline constexpr ImVec4 success{0.44f, 0.82f, 0.64f, 1.0f};
    inline constexpr ImVec4 warning{1.0f, 0.76f, 0.45f, 1.0f};
    inline constexpr ImVec4 error{1.0f, 0.54f, 0.56f, 1.0f};
    inline constexpr Color canvas{23, 27, 33, 255};
    inline constexpr Color grid{39, 46, 55, 255};
    inline constexpr Color majorGrid{51, 60, 72, 255};
    inline constexpr Color axisX{229, 132, 138, 255};
    inline constexpr Color axisY{119, 204, 158, 255};
    inline constexpr Color gridX{125, 74, 82, 255};
    inline constexpr Color gridY{69, 111, 92, 255};
    inline constexpr Color selection{248, 203, 111, 255};
    inline constexpr Color gripFill{60, 50, 33, 255};

    void Apply();
    ImVec4 Tint(Color color);
    float ButtonWidth(const char* label);
    bool IconButton(const char* label, Icon icon, float width = 0.0f, bool selected = false);
    bool FileRow(const char* name, Icon icon, ImVec4 tint, ImGuiSelectableFlags flags = 0);
}

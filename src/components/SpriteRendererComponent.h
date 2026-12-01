#pragma once
#include "raylib.h"
#include <string>

namespace real
{
    struct SpriteRendererComponent
    {
        std::string texturePath;
        Vector2 size{32, 32};
        // RGB задаёт цвет заливки или множитель цвета текстуры. Альфа умножает альфу пикселя.
        Color tint{255, 255, 255, 255};
        int layer = 0;
        bool visible = true;
        bool flipX = false;
        bool flipY = false;
    };
}

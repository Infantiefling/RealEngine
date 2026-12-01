#pragma once
#include "raylib.h"


namespace real
{
    struct TransformComponent
    {
        Vector2 position{};
        float rotation = 0;
        Vector2 scale{1, 1};
    };
}

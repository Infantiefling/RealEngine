#pragma once
#include "raylib.h"


namespace real
{
    struct BoxColliderComponent
    {
        Vector2 size{32, 32};
        Vector2 offset{};
        bool isTrigger = false;
        bool enabled = true;
    };
}

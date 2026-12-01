#pragma once
#include "raylib.h"


namespace real
{
    struct CameraComponent
    {
        float zoom = 1;
        bool isPrimary = false;
    };
}

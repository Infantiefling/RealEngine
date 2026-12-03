#pragma once
#include "raylib.h"


namespace real
{
    enum class BodyType { Static, Dynamic, Kinematic };

    struct RigidbodyComponent
    {
        BodyType bodyType = BodyType::Dynamic;
        Vector2 velocity{};
        float mass = 1;
        float gravityScale = 1;
        bool isGrounded = false;
    };
}

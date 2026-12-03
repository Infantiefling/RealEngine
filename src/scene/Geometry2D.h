#pragma once
#include "Scene.h"
#include <array>

namespace real
{
    using Quad = std::array<Vector2,4>;
    namespace Geometry2D
    {
        Quad TransformBox(Matrix world, Vector2 size, Vector2 offset = {});
        Rectangle Bounds(const Quad& corners);
        Rectangle ColliderBounds(Matrix world, const BoxColliderComponent& box);
        std::optional<Vector2> ToParentSpace(const Scene& scene, EntityId id, Vector2 worldPoint);
    }
}

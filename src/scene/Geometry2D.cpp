#include "Geometry2D.h"
#include "raymath.h"
#include <cmath>

namespace real::Geometry2D
{
    Quad TransformBox(Matrix world, Vector2 size, Vector2 offset)
    {
        const auto half = Vector2Scale(size, 0.5f);
        Quad corners{{{-half.x,-half.y},{-half.x,half.y},{half.x,half.y},{half.x,-half.y}}};
        for (auto& corner : corners) corner = Vector2Transform(Vector2Add(corner, offset), world);
        return corners;
    }

    std::optional<Vector2> ToParentSpace(const Scene& scene, EntityId id, Vector2 worldPoint)
    {
        if (!scene.FindEntity(id)) return {};
        auto parent = scene.GetParent(id);
        if (!parent) return worldPoint;
        auto m = *scene.GetWorldTransform(*parent);
        float determinant = m.m0*m.m5 - m.m4*m.m1;
        if (!std::isfinite(determinant) || std::abs(determinant) < 1e-8f) return {};
        return Vector2Transform(worldPoint, MatrixInvert(m));
    }

    Rectangle ColliderBounds(Matrix world, const BoxColliderComponent& box)
    {
        if (!(box.size.x > 0 && box.size.y > 0) ||
            !(std::abs(world.m0*world.m5-world.m4*world.m1) > 1e-8f)) return {};
        const auto bounds = Bounds(TransformBox(world,box.size,box.offset));
        return std::isfinite(bounds.x+bounds.width) && std::isfinite(bounds.y+bounds.height) ? bounds : Rectangle{};
    }

    Rectangle Bounds(const Quad& corners)
    {
        Vector2 low = corners.front(), high = corners.front();
        for (auto corner : corners)
        {
            low = Vector2Min(low,corner);
            high = Vector2Max(high,corner);
        }
        return {low.x,low.y,high.x-low.x,high.y-low.y};
    }
}

#pragma once
#include "scene/Scene.h"
#include "ResourceManager.h"
#include <array>

namespace real
{
    using Quad = std::array<Vector2, 4>;
    struct SceneSprite
    {
        EntityId id;
        int layer;
        Quad corners;
    };

    namespace Renderer2D
    {
        Quad TransformBox(Matrix world, Vector2 size, Vector2 offset = {});
        std::vector<SceneSprite> Collect(const Scene& scene);
        std::optional<EntityId> Pick(const std::vector<SceneSprite>& sprites, Vector2 point);
        std::optional<Vector2> ToParentSpace(const Scene& scene, EntityId id, Vector2 worldPoint);
        void Draw(const Scene& scene, const std::vector<SceneSprite>& sprites, ResourceManager& resources);
    }
}

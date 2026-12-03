#pragma once
#include "scene/Scene.h"
#include "ResourceManager.h"
#include "scene/Geometry2D.h"

namespace real
{
    struct SceneSprite
    {
        EntityId id;
        int layer;
        Quad corners;
    };

    namespace Renderer2D
    {
        using Geometry2D::TransformBox;
        std::vector<SceneSprite> Collect(const Scene& scene);
        std::optional<EntityId> Pick(const std::vector<SceneSprite>& sprites, Vector2 point);
        using Geometry2D::ToParentSpace;
        void Draw(const Scene& scene, const std::vector<SceneSprite>& sprites, ResourceManager& resources);
    }
}

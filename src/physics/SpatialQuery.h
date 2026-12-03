#pragma once
#include "scene/Geometry2D.h"

namespace real
{
    struct CastHit
    {
        EntityId id;
        Vector2 point;
        Vector2 normal;
        float distance;
    };

    class SpatialQuery
    {
    public:
        explicit SpatialQuery(const Scene& scene) : m_Scene(scene) {}
        std::optional<Rectangle> Bounds(EntityId id) const;
        std::optional<CastHit> Raycast(Vector2 origin, Vector2 direction, float limit,
            EntityId exclude = 0, bool ignoreTriggers = true) const;
        std::optional<CastHit> BoxCast(Rectangle box, Vector2 direction, float limit,
            EntityId exclude = 0, bool ignoreTriggers = true) const;
        std::vector<EntityId> Overlaps(Rectangle box, EntityId exclude = 0, bool ignoreTriggers = true) const;
    private:
        const Scene& m_Scene;
        std::optional<Rectangle> Candidate(EntityId id, EntityId exclude, bool ignoreTriggers) const;
    };
}

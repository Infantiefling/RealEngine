#include "SpatialQuery.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace real
{
    std::optional<Rectangle> SpatialQuery::Bounds(EntityId id) const
    {
        const auto* entity = m_Scene.FindEntity(id);
        if (!entity || !entity->IsActive() || !entity->HasComponent<BoxColliderComponent>()) return {};

        const auto& box = entity->GetComponent<BoxColliderComponent>();
        if (!box.enabled) return {};

        auto r = Geometry2D::ColliderBounds(*m_Scene.GetWorldTransform(id),box);
        if (r.width <= 0 || r.height <= 0) return {};
        return r;
    }

    std::optional<Rectangle> SpatialQuery::Candidate(EntityId id, EntityId exclude, bool ignoreTriggers) const
    {
        if (id == exclude) return {};
        auto box = Bounds(id);
        if (box && ignoreTriggers && m_Scene.FindEntity(id)->GetComponent<BoxColliderComponent>().isTrigger) return {};
        return box;
    }

    std::vector<EntityId> SpatialQuery::Overlaps(Rectangle box, EntityId exclude, bool ignoreTriggers) const
    {
        std::vector<EntityId> hits;
        if (!(box.width > 0 && box.height > 0)) return hits;

        for (auto id : m_Scene.GetEntities())
            if (auto r = Candidate(id,exclude,ignoreTriggers); r && CheckCollisionRecs(*r,box)) hits.push_back(id);
        return hits;
    }

    std::optional<CastHit> SpatialQuery::Raycast(Vector2 origin, Vector2 direction, float limit,
        EntityId exclude, bool ignoreTriggers) const
    {
        return BoxCast({origin.x,origin.y,0,0},direction,limit,exclude,ignoreTriggers);
    }

    std::optional<CastHit> SpatialQuery::BoxCast(Rectangle box, Vector2 direction, float limit,
        EntityId exclude, bool ignoreTriggers) const
    {
        const float length = std::hypot(direction.x,direction.y);
        if (!(length > 0 && std::isfinite(length) && limit >= 0 && std::isfinite(limit)) ||
            !(box.width >= 0 && box.height >= 0 && std::isfinite(box.x+box.width) && std::isfinite(box.y+box.height))) return {};

        const Vector2 d{direction.x/length,direction.y/length};
        const Vector2 half{box.width/2,box.height/2}, origin{box.x+half.x,box.y+half.y};
        std::optional<CastHit> best;

        for (auto id : m_Scene.GetEntities())
        {
            auto r = Candidate(id,exclude,ignoreTriggers);
            if (!r) continue;

            float enter = -std::numeric_limits<float>::infinity(), leave = std::numeric_limits<float>::infinity();
            Vector2 normal{};

            // Луч центра против AABB, расширенного на полуразмеры движущегося тела.
            auto slab = [&](float p, float v, float low, float high, Vector2 axis)
            {
                if (v == 0) return p >= low && p <= high;
                float a = (low-p)/v, b = (high-p)/v;
                if (a > b) std::swap(a,b);
                if (a > enter)
                {
                    enter = a;
                    normal = v > 0 ? Vector2{-axis.x,-axis.y} : axis;
                }
                leave = std::min(leave,b);
                return enter <= leave;
            };
            if (!slab(origin.x,d.x,r->x-half.x,r->x+r->width+half.x,{1,0}) ||
                !slab(origin.y,d.y,r->y-half.y,r->y+r->height+half.y,{0,1}) || leave <= 0) continue;

            float t = std::max(0.f,enter);
            if (t > limit || (best && best->distance <= t)) continue;

            Vector2 point{std::clamp(origin.x+d.x*t,r->x,r->x+r->width),
                          std::clamp(origin.y+d.y*t,r->y,r->y+r->height)};
            best = CastHit{id,point,enter < 0 ? Vector2{} : normal,t};
        }
        return best;
    }
}

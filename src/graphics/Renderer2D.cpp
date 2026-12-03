#include "Renderer2D.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace real::Renderer2D
{


    std::vector<SceneSprite> Collect(const Scene& scene)
    {
        std::vector<SceneSprite> sprites;
        for (auto id : scene.GetEntities())
        {
            auto& entity = *scene.FindEntity(id);
            if (!entity.IsActive() || !entity.HasComponent<SpriteRendererComponent>()) continue;
            auto& sprite = entity.GetComponent<SpriteRendererComponent>();
            if (sprite.visible) sprites.push_back({id, sprite.layer, TransformBox(*scene.GetWorldTransform(id), sprite.size)});
        }

        std::sort(sprites.begin(), sprites.end(), [](const auto& a, const auto& b) {
            return std::tie(a.layer,a.id) < std::tie(b.layer,b.id);
        });
        return sprites;
    }

    static float Cross(Vector2 a, Vector2 b) { return a.x*b.y - a.y*b.x; }

    std::optional<EntityId> Pick(const std::vector<SceneSprite>& sprites, Vector2 point)
    {
        for (auto it = sprites.rbegin(); it != sprites.rend(); ++it)
        {
            const auto& q = it->corners;
            auto u = Vector2Subtract(q[3], q[0]);
            auto v = Vector2Subtract(q[1], q[0]);
            auto d = Vector2Subtract(point, q[0]);
            float det = Cross(u,v);
            if (det == 0) continue;
            float x = Cross(d,v)/det, y = Cross(u,d)/det;
            if (x >= 0 && x <= 1 && y >= 0 && y <= 1) return it->id;
        }
        return {};
    }



    void Draw(const Scene& scene, const std::vector<SceneSprite>& sprites, ResourceManager& resources)
    {
        for (const auto& item : sprites)
        {
            const auto& sprite = scene.FindEntity(item.id)->GetComponent<SpriteRendererComponent>();
            Texture2D texture{};
            if (!sprite.texturePath.empty()) texture = resources.GetTexture(sprite.texturePath);
            const auto color = !sprite.texturePath.empty() && !texture.id ? Color{255,0,255,sprite.tint.a} : sprite.tint;
            const auto& q = item.corners;
            bool mirrored = Cross(Vector2Subtract(q[1],q[0]), Vector2Subtract(q[3],q[0])) > 0;
            rlSetTexture(texture.id ? texture.id : rlGetTextureIdDefault());
            rlBegin(RL_QUADS);
            rlColor4ub(color.r,color.g,color.b,color.a);
            for (int j = 0; j < 4; ++j)
            {
                int i = mirrored ? 3-j : j;
                rlTexCoord2f((i >= 2) != sprite.flipX, (i == 1 || i == 2) != sprite.flipY);
                rlVertex2f(q[i].x,q[i].y);
            }
            rlEnd();
            rlSetTexture(0);
        }
    }
}

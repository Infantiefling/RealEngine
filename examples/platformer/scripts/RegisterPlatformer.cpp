#include "RegisterPlatformer.h"
#include "scripting/ScriptRegistry.h"

namespace real
{
    namespace
    {
        class PlayerController final : public Script
        {
            static constexpr float moveSpeed = 180, jumpSpeed = 380;
            int m_Collected = 0;
            void OnFixedUpdate(float) override
            {
                auto& ctx = Context();
                const auto id = ctx.Self();
                const auto& input = ctx.Controls();
                const int direction = int(input.IsKeyDown(KEY_D) || input.IsKeyDown(KEY_RIGHT))
                    - int(input.IsKeyDown(KEY_A) || input.IsKeyDown(KEY_LEFT));
                auto velocity = ctx.GetVelocity(id);
                if (!velocity) return;
                velocity->x = direction * moveSpeed;
                const bool jumpPressed = input.IsKeyPressed(KEY_SPACE) || input.IsKeyPressed(KEY_UP);
                if (ctx.IsGrounded(id) && jumpPressed) velocity->y = -jumpSpeed;
                ctx.SetVelocity(id, *velocity);
                if (auto* sprite = ctx.GetComponent<SpriteRendererComponent>(id); sprite && direction)
                    sprite->flipX = direction < 0;
            }

            void OnTriggerEnter(const ScriptContact& contact) override
            {
                auto* item = Context().Find(contact.other);
                if (item && item->GetTag() == "Collectible")
                    Context().Log("Items collected: " + std::to_string(++m_Collected));
            }
        };

        class EnemyPatrol final : public Script
        {
            float m_Origin = 0, m_Direction = 1;
            void OnStart() override { m_Origin = Context().WorldPosition(Context().Self()).value().x; }

            void OnFixedUpdate(float) override
            {
                auto& ctx = Context();
                const auto id = ctx.Self();
                const float x = ctx.WorldPosition(id).value().x;
                if (x >= m_Origin + 30) m_Direction = -1;
                if (x <= m_Origin - 30) m_Direction = 1;
                ctx.SetVelocity(id, {40 * m_Direction, 0});
                if (auto* sprite = ctx.GetComponent<SpriteRendererComponent>(id)) sprite->flipX = m_Direction < 0;
            }
        };

        bool IsPlayer(const ScriptContext& ctx, EntityId id)
        {
            auto* entity = ctx.Find(id);
            return entity && entity->GetTag() == "Player";
        }

        class Collectible final : public Script
        {
            bool m_Claimed = false;
            void OnTriggerEnter(const ScriptContact& contact) override
            {
                if (m_Claimed || !IsPlayer(Context(), contact.other)) return;
                m_Claimed = true;
                Context().Destroy(Context().Self());
            }
        };

        class DamageZone final : public Script
        {
            void OnTriggerEnter(const ScriptContact& contact) override
            {
                if (IsPlayer(Context(), contact.other))
                {
                    Context().Log("Hazard reached. Restarting level.");
                    Context().RestartScene();
                }
            }
        };

        class LevelExit final : public Script
        {
            bool m_Finished = false;
            void OnTriggerEnter(const ScriptContact& contact) override
            {
                if (m_Finished || !IsPlayer(Context(), contact.other)) return;
                m_Finished = true;
                Context().Log("Level complete!");
                Context().LoadScene("scenes/PhysicsLab.scene.json");
            }
        };
    }

    void RegisterPlatformerScripts(ScriptRegistry& registry)
    {
        registry.Register<PlayerController>("PlayerController");
        registry.Register<EnemyPatrol>("EnemyPatrol");
        registry.Register<Collectible>("Collectible");
        registry.Register<DamageZone>("DamageZone");
        registry.Register<LevelExit>("LevelExit");
    }
}

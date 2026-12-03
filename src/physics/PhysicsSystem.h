#pragma once
#include "scene/Scene.h"
#include <map>
#include <functional>
#include <span>

namespace real
{
    enum class PhysicsEventType
    {
        CollisionEnter, CollisionStay, CollisionExit, TriggerEnter, TriggerStay, TriggerExit
    };

    struct PhysicsEvent
    {
        PhysicsEventType type;
        EntityId first, second;
        Vector2 normal; // От первого тела ко второму; для триггеров равна нулю.
    };

    class PhysicsSystem
    {
    public:
        explicit PhysicsSystem(Scene& runtime);
        PhysicsSystem(const PhysicsSystem&) = delete;
        PhysicsSystem& operator=(const PhysicsSystem&) = delete;
        void Update(double deltaTime, const std::function<void(float)>& beforeStep = {},
            const std::function<void(std::span<const PhysicsEvent>)>& afterStep = {});
        bool SetGravity(Vector2 gravity);
        Vector2 GetGravity() const;
        bool SetVelocity(EntityId id, Vector2 velocity);
        std::optional<Vector2> GetVelocity(EntityId id) const;
        // Силы суммируются до следующего фиксированного шага; импульс действует сразу.
        bool AddForce(EntityId id, Vector2 force);
        bool AddImpulse(EntityId id, Vector2 impulse);
        bool SetGravityScale(EntityId id, float scale);
        bool IsGrounded(EntityId id) const;
        // События всех фиксированных шагов последнего Update, сначала Exit, затем Enter/Stay по ID внутри каждого шага.
        const std::vector<PhysicsEvent>& GetEvents() const;

    private:
        struct Contact { bool trigger; Vector2 normal; };
        using Pair = std::pair<EntityId,EntityId>;
        using Contacts = std::map<Pair,Contact>;
        Scene& m_Scene;
        Vector2 m_Gravity{0,980};
        double m_Accumulator = 0;
        std::map<EntityId,Vector2> m_Forces;
        Contacts m_Previous;
        std::vector<PhysicsEvent> m_Events;
        void Step(float dt);
        void Publish(Contacts contacts);
    };
}

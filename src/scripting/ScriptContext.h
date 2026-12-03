#pragma once
#include "Input.h"
#include "physics/SpatialQuery.h"
#include "audio/AudioBank.h"
#include "physics/PhysicsSystem.h"
#include <filesystem>

namespace real
{
    class ScriptSystem;
    class Script;
    class ScriptContext
    {
    public:
        EntityId Self() const;
        SpatialQuery Query() const;
        AudioBank& Audio() const;
        unsigned RestartCount() const;
        Script* FindScript(EntityId id) const;
        const Scene& Objects() const;
        const Input& Controls() const;
        Entity* Find(EntityId id) const;
        EntityId Create(std::string name = "Empty Entity");
        void Destroy(EntityId id);
        bool SetParent(EntityId child, EntityId parent);
        bool RemoveParent(EntityId child);
        std::optional<Vector2> WorldPosition(EntityId id) const;
        bool SetWorldPosition(EntityId id, Vector2 position);
        bool Move(EntityId id, Vector2 worldDelta);
        template<class T> T* GetComponent(EntityId id) const
        {
            auto* entity = Find(id);
            return entity && entity->HasComponent<T>() ? &entity->GetComponent<T>() : nullptr;
        }

        template<class T> bool HasComponent(EntityId id) const { return GetComponent<T>(id) != nullptr; }

        template<class T> T* AddComponent(EntityId id)
        {
            auto* entity = Find(id);
            return entity ? &entity->AddComponent<T>() : nullptr;
        }

        template<class T> bool RemoveComponent(EntityId id)
        {
            auto* entity = Find(id);
            return entity && entity->RemoveComponent<T>();
        }
        bool SetVelocity(EntityId id, Vector2 velocity);
        std::optional<Vector2> GetVelocity(EntityId id) const;
        bool AddForce(EntityId id, Vector2 force);
        bool AddImpulse(EntityId id, Vector2 impulse);
        bool IsGrounded(EntityId id) const;
        bool SetGravityScale(EntityId id, float scale);
        void RestartScene();
        void LoadScene(std::filesystem::path path);
        void Log(std::string message);

    private:
        friend class ScriptSystem;
        ScriptContext(ScriptSystem& system, EntityId id);
        ScriptSystem& m_System;
        EntityId m_Id;
    };
}

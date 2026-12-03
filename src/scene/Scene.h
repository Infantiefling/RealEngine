#pragma once
#include "Entity.h"
#include <unordered_map>
#include <vector>

namespace real
{
    class Scene
    {
    public:
        Scene() = default;
        Scene(const Scene&) = default;
        Scene& operator=(Scene other);
        Entity& CreateEntity(std::string name = "Empty Entity");
        bool DestroyEntity(EntityId id);
        Entity* FindEntity(EntityId id);
        const Entity* FindEntity(EntityId id) const;
        std::vector<EntityId> FindByName(const std::string& name) const;
        std::vector<EntityId> FindByTag(const std::string& tag) const;
        std::vector<EntityId> GetEntities() const;
        void Clear();
        EntityId GetLastId() const;
        void Swap(Scene& other) noexcept;

        // Смена родителя сохраняет локальное преобразование.
        bool SetParent(EntityId child, EntityId parent);
        bool RemoveParent(EntityId child);
        std::optional<EntityId> GetParent(EntityId id) const;
        std::vector<EntityId> GetChildren(EntityId id) const;
        std::vector<EntityId> GetRootEntities() const;
        bool IsDescendantOf(EntityId child, EntityId ancestor) const;
        std::optional<Matrix> GetWorldTransform(EntityId id) const;

    private:
        friend class SceneSerializer;
        // Вызывается только при восстановлении новой временной сцены.
        Entity& RestoreEntity(EntityId id, std::string name);
        std::unordered_map<EntityId, Entity> m_Entities;
        EntityId m_LastId = 0;
    };
}

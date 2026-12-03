#include "Scene.h"
#include "raymath.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace real
{
    Scene& Scene::operator=(Scene other)
    {
        m_Entities.swap(other.m_Entities);
        m_LastId = std::max(m_LastId, other.m_LastId);
        return *this;
    }

    Entity& Scene::CreateEntity(std::string name)
    {
        if (m_LastId == std::numeric_limits<EntityId>::max())
            throw std::overflow_error("Entity ID limit reached");
        const auto id = ++m_LastId;
        return m_Entities.try_emplace(id, id, std::move(name)).first->second;
    }

    void Scene::Swap(Scene& other) noexcept
    {
        m_Entities.swap(other.m_Entities);
        std::swap(m_LastId,other.m_LastId);
    }

    EntityId Scene::GetLastId() const { return m_LastId; }

    Entity& Scene::RestoreEntity(EntityId id, std::string name)
    {
        auto [it, inserted] = m_Entities.try_emplace(id, id, std::move(name));
        if (!inserted || !id) throw std::invalid_argument("Invalid or duplicate entity ID");
        m_LastId = std::max(m_LastId, id);
        return it->second;
    }

    Entity* Scene::FindEntity(EntityId id)
    {
        auto it = m_Entities.find(id);
        return it == m_Entities.end() ? nullptr : &it->second;
    }

    const Entity* Scene::FindEntity(EntityId id) const
    {
        auto it = m_Entities.find(id);
        return it == m_Entities.end() ? nullptr : &it->second;
    }

    template<class Predicate>
    static std::vector<EntityId> Collect(const std::unordered_map<EntityId, Entity>& entities, Predicate matches)
    {
        std::vector<EntityId> ids;
        for (const auto& [id, entity] : entities)
            if (matches(entity)) ids.push_back(id);
        std::sort(ids.begin(), ids.end());
        return ids;
    }

    std::vector<EntityId> Scene::GetEntities() const
    {
        return Collect(m_Entities, [&](const Entity& entity) { return true; });
    }

    std::vector<EntityId> Scene::FindByName(const std::string& name) const
    {
        return Collect(m_Entities, [&](const Entity& entity) { return entity.GetName() == name; });
    }

    std::vector<EntityId> Scene::FindByTag(const std::string& tag) const
    {
        return Collect(m_Entities, [&](const Entity& entity) { return entity.GetTag() == tag; });
    }

    std::vector<EntityId> Scene::GetRootEntities() const
    {
        return Collect(m_Entities, [&](const Entity& entity) { return !entity.m_Parent; });
    }

    std::vector<EntityId> Scene::GetChildren(EntityId id) const
    {
        return Collect(m_Entities, [&](const Entity& entity) { return entity.m_Parent == id; });
    }

    void Scene::Clear() { m_Entities.clear(); }

    std::optional<EntityId> Scene::GetParent(EntityId id) const
    {
        const auto* entity = FindEntity(id);
        return entity ? entity->m_Parent : std::nullopt;
    }

    bool Scene::IsDescendantOf(EntityId child, EntityId ancestor) const
    {
        for (auto parent = GetParent(child); parent; parent = GetParent(*parent))
            if (*parent == ancestor) return true;
        return false;
    }

    bool Scene::SetParent(EntityId child, EntityId parent)
    {
        auto* entity = FindEntity(child);
        if (!entity || !FindEntity(parent) || child == parent || IsDescendantOf(parent, child))
            return false;
        entity->m_Parent = parent;
        return true;
    }

    bool Scene::RemoveParent(EntityId child)
    {
        auto* entity = FindEntity(child);
        if (!entity) return false;
        entity->m_Parent.reset();
        return true;
    }

    bool Scene::DestroyEntity(EntityId id)
    {
        if (!FindEntity(id)) return false;
        std::vector<EntityId> branch{id};
        for (std::size_t index = 0; index < branch.size(); ++index)
        {
            auto children = GetChildren(branch[index]);
            branch.insert(branch.end(), children.begin(), children.end());
        }
        for (auto member : branch) m_Entities.erase(member);
        return true;
    }

    std::optional<Matrix> Scene::GetWorldTransform(EntityId id) const
    {
        const auto* entity = FindEntity(id);
        if (!entity) return std::nullopt;
        Matrix world = MatrixIdentity();
        while (entity)
        {
            const auto& local = entity->GetComponent<TransformComponent>();
            world = MatrixMultiply(world, MatrixScale(local.scale.x, local.scale.y, 1));
            world = MatrixMultiply(world, MatrixRotateZ(local.rotation * DEG2RAD));
            world = MatrixMultiply(world, MatrixTranslate(local.position.x, local.position.y, 0));
            entity = entity->m_Parent ? FindEntity(*entity->m_Parent) : nullptr;
        }
        return world;
    }
}

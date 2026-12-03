#include "Entity.h"
#include <utility>

namespace real
{
    Entity::Entity(EntityId id, std::string name) : m_Id(id), m_Name(std::move(name)) {}
    Entity& Entity::operator=(const Entity& other)
    {
        m_Name = other.m_Name;
        m_Tag = other.m_Tag;
        m_Active = other.m_Active;
        m_Transform = other.m_Transform;
        m_Components = other.m_Components;
        return *this;
    }

    EntityId Entity::GetId() const { return m_Id; }

    const std::string& Entity::GetName() const { return m_Name; }

    const std::string& Entity::GetTag() const { return m_Tag; }

    bool Entity::IsActive() const { return m_Active; }

    void Entity::SetName(std::string name) { m_Name = std::move(name); }

    void Entity::SetTag(std::string tag) { m_Tag = std::move(tag); }

    void Entity::SetActive(bool active) { m_Active = active; }
}

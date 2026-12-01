#pragma once
#include "../components/TransformComponent.h"
#include "../components/SpriteRendererComponent.h"
#include "../components/BoxColliderComponent.h"
#include "../components/RigidbodyComponent.h"
#include "../components/CameraComponent.h"
#include "../components/ScriptComponent.h"
#include <cstdint>
#include <optional>
#include <tuple>
#include <type_traits>

namespace real
{
    using EntityId = std::uint64_t;

    class Entity
    {
    public:
        Entity(EntityId id, std::string name);
        Entity(const Entity&) = default;
        // Присваивание переносит настройки, сохраняя ID и родителя получателя.
        Entity& operator=(const Entity& other);
        EntityId GetId() const;
        const std::string& GetName() const;
        const std::string& GetTag() const;
        bool IsActive() const;
        void SetName(std::string name);
        void SetTag(std::string tag);
        void SetActive(bool active);

        template<class T> bool HasComponent() const
        {
            if constexpr (std::is_same_v<T, TransformComponent>) return true;
            else return std::get<std::optional<T>>(m_Components).has_value();
        }

        // Для отсутствующего компонента value() бросает std::bad_optional_access.
        template<class T> T& GetComponent()
        {
            if constexpr (std::is_same_v<T, TransformComponent>) return m_Transform;
            else return std::get<std::optional<T>>(m_Components).value();
        }

        template<class T> const T& GetComponent() const
        {
            if constexpr (std::is_same_v<T, TransformComponent>) return m_Transform;
            else return std::get<std::optional<T>>(m_Components).value();
        }

        template<class T> T& AddComponent()
        {
            if constexpr (!std::is_same_v<T, TransformComponent>)
            {
                auto& slot = std::get<std::optional<T>>(m_Components);
                if (!slot) slot.emplace();
            }
            return GetComponent<T>();
        }

        template<class T> bool RemoveComponent()
        {
            if constexpr (std::is_same_v<T, TransformComponent>) return false;
            else
            {
                auto& slot = std::get<std::optional<T>>(m_Components);
                if (!slot) return false;
                slot.reset();
                return true;
            }
        }

    private:
        friend class Scene;
        const EntityId m_Id;
        std::string m_Name;
        std::string m_Tag;
        bool m_Active = true;
        std::optional<EntityId> m_Parent;
        TransformComponent m_Transform;
        std::tuple<std::optional<SpriteRendererComponent>,
                   std::optional<BoxColliderComponent>,
                   std::optional<RigidbodyComponent>,
                   std::optional<CameraComponent>,
                   std::optional<ScriptComponent>> m_Components;
    };
}

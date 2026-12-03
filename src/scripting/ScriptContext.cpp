#include "ScriptSystem.h"
#include "scene/Geometry2D.h"
#include <cmath>

namespace real
{
    ScriptContext::ScriptContext(ScriptSystem& system, EntityId id) : m_System(system), m_Id(id) {}

    SpatialQuery ScriptContext::Query() const { return SpatialQuery(Objects()); }

    AudioBank& ScriptContext::Audio() const { return m_System.m_Audio; }

    unsigned ScriptContext::RestartCount() const { return m_System.m_RestartCount; }

    Script* ScriptContext::FindScript(EntityId id) const
    {
        auto it = m_System.m_Instances.find(id);
        return it != m_System.m_Instances.end() && m_System.Runnable(id,it->second) ? it->second.script.get() : nullptr;
    }

    EntityId ScriptContext::Self() const { return m_Id; }

    const Scene& ScriptContext::Objects() const { return m_System.m_Scene; }

    const Input& ScriptContext::Controls() const { return m_System.m_Input; }

    Entity* ScriptContext::Find(EntityId id) const { return m_System.m_Scene.FindEntity(id); }

    EntityId ScriptContext::Create(std::string name) { return m_System.m_Scene.CreateEntity(std::move(name)).GetId(); }

    void ScriptContext::Destroy(EntityId id) { m_System.m_Destroy.insert(id); }

    bool ScriptContext::SetParent(EntityId child, EntityId parent) { return m_System.m_Scene.SetParent(child, parent); }

    bool ScriptContext::RemoveParent(EntityId child) { return m_System.m_Scene.RemoveParent(child); }

    std::optional<Vector2> ScriptContext::WorldPosition(EntityId id) const
    {
        auto matrix = Objects().GetWorldTransform(id);
        if (!matrix) return {};
        return Vector2{matrix->m12, matrix->m13};
    }

    bool ScriptContext::SetWorldPosition(EntityId id, Vector2 position)
    {
        auto local = Geometry2D::ToParentSpace(Objects(), id, position);
        if (!local || !std::isfinite(local->x) || !std::isfinite(local->y)) return false;
        GetComponent<TransformComponent>(id)->position = *local;
        return true;
    }

    bool ScriptContext::Move(EntityId id, Vector2 delta)
    {
        auto position = WorldPosition(id);
        return position && SetWorldPosition(id, {position->x + delta.x, position->y + delta.y});
    }

    bool ScriptContext::SetVelocity(EntityId id, Vector2 v) { return m_System.m_Physics.SetVelocity(id,v); }

    std::optional<Vector2> ScriptContext::GetVelocity(EntityId id) const { return m_System.m_Physics.GetVelocity(id); }

    bool ScriptContext::AddForce(EntityId id, Vector2 f) { return m_System.m_Physics.AddForce(id,f); }

    bool ScriptContext::AddImpulse(EntityId id, Vector2 p) { return m_System.m_Physics.AddImpulse(id,p); }

    bool ScriptContext::SetGravityScale(EntityId id, float s) { return m_System.m_Physics.SetGravityScale(id,s); }

    bool ScriptContext::IsGrounded(EntityId id) const { return m_System.m_Physics.IsGrounded(id); }

    void ScriptContext::Log(std::string message) { m_System.m_Messages.push_back(std::move(message)); }

    void ScriptContext::RestartScene() { if (!m_System.m_Request) m_System.m_Request.emplace(); }

    void ScriptContext::LoadScene(std::filesystem::path path)
    {
        if (!path.empty() && !m_System.m_Request) m_System.m_Request = std::move(path);
    }
}

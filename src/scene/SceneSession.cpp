#include "SceneSession.h"

namespace real
{
    void SceneSession::Start()
    {
        if (m_Runtime) return;
        m_Runtime.emplace(m_Edit);
        m_Physics.emplace(*m_Runtime);
    }
    void SceneSession::Stop()
    {
        m_Physics.reset();
        m_Runtime.reset();
    }
    PhysicsSystem* SceneSession::GetPhysics() { return m_Physics ? &*m_Physics : nullptr; }
    bool SceneSession::IsPlaying() const { return m_Runtime.has_value(); }
    Scene& SceneSession::GetActiveScene() { return m_Runtime ? *m_Runtime : m_Edit; }
    Scene& SceneSession::GetEditScene() { return m_Edit; }
    void SceneSession::Update(float deltaTime)
    {
        if (m_Physics) m_Physics->Update(deltaTime);
    }
}

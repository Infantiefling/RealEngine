#pragma once
#include "physics/PhysicsSystem.h"

namespace real
{
    class SceneSession
    {
    public:
        void Start();
        void Stop();
        bool IsPlaying() const;
        Scene& GetActiveScene();
        Scene& GetEditScene();
        void Update(float deltaTime);
        PhysicsSystem* GetPhysics();
    private:
        Scene m_Edit;
        std::optional<Scene> m_Runtime;
        std::optional<PhysicsSystem> m_Physics;
    };
}

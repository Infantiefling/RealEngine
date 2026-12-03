#pragma once

#include "../editor/Editor.h"

namespace real
{
    class Engine
    {
    public:
        Engine() = default;
        ~Engine() = default;

        ScriptRegistry& GetRegistry();
        void Run();

    private:
        void Init();
        void Update(float deltaTime);
        void Render();
        void Shutdown();

        SceneSession m_Session;
        Editor m_Editor{m_Session};

    };
}

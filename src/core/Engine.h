#pragma once

#include "../editor/Editor.h"

namespace real
{
    class Engine
    {
    public:
        Engine() = default;
        ~Engine() = default;

        void Run();

    private:
        void Init();
        void Update(float deltaTime);
        void Render();
        void Shutdown();

        Scene m_Scene;
        Editor m_Editor{m_Scene};

    };
}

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

        Editor m_Editor;

    };
}

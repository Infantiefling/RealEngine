#include "Engine.h"
#include "raylib.h"
#include "rlImGui.h"

namespace real
{
    ScriptRegistry& Engine::GetRegistry() { return m_Session.GetRegistry(); }

    void Engine::Init()
    {
        SetConfigFlags(FLAG_WINDOW_RESIZABLE);
        InitWindow(1280, 720, "Real Engine");
        SetWindowMinSize(640, 400);
        SetExitKey(KEY_NULL);
        SetTargetFPS(60);

        rlImGuiSetup(true);
        m_Editor.Init();
    }

    void Engine::Update(float deltaTime)
    {
        if (m_Session.IsPlaying()) m_Session.Update(deltaTime, m_Editor.GetGameInput());
    }

    void Engine::Shutdown()
    {
        m_Editor.Shutdown();
        rlImGuiShutdown();
        CloseWindow();
    }

    void Engine::Render()
    {
        BeginDrawing();

        ClearBackground(Color{25, 28, 36, 255});

        rlImGuiBegin();
        m_Editor.Render();
        rlImGuiEnd();

        EndDrawing();
    }

    void Engine::Run()
    {
        Init();

        while (!m_Editor.ShouldClose())
        {
            if (WindowShouldClose()) m_Editor.RequestClose();
            float deltaTime = GetFrameTime();

            Update(deltaTime);
            Render();
        }
        Shutdown();

    }
}

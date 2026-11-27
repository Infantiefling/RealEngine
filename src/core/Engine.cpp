#include "Engine.h"
#include "raylib.h"
#include "imgui.h"
#include "rlImGui.h"

namespace real
{
    void Engine::Init()
    {
        InitWindow(1280, 720, "Real Engine");
        SetTargetFPS(60);

        rlImGuiSetup(true);
    }
    void Engine::Update(float deltaTime)
    {
        // ...
    }
    void Engine::Shutdown()
    {
        rlImGuiShutdown();
        CloseWindow();
    }

    void Engine::Render()
    {
        BeginDrawing();

        ClearBackground(Color{25, 28, 36, 255});

        rlImGuiBegin();
        ImGui::ShowDemoWindow();
        rlImGuiEnd();

        EndDrawing();
    }

    void Engine::Run()
    {
        Init();

        while (!WindowShouldClose())
        {
            float deltaTime = GetFrameTime();

            Update(deltaTime);
            Render();
        }
        Shutdown();

    }
}

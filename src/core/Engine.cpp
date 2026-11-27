#include "Engine.h"
#include "raylib.h"

namespace real
{
    void Engine::Init()
    {
        InitWindow(1280, 720, "Real Engine");
        SetTargetFPS(60);
    }
    void Engine::Update(float deltaTime)
    {
        // ...
    }
    void Engine::Shutdown()
    {
        CloseWindow();
    }

    void Engine::Render()
    {
        BeginDrawing();

        ClearBackground(Color{25, 28, 36, 255});

        DrawText("Real Engine", 40, 40, 40, RAYWHITE);
        DrawText("Version 0.1.0", 40, 95, 20, GRAY);

        DrawFPS(40, 140);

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

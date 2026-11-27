
#include "raylib.h"

int main()
{
    InitWindow(1280, 720, "Real Engine");

    SetTargetFPS(0);

    while (!WindowShouldClose())
    {
        BeginDrawing();

        ClearBackground(Color{25, 28, 36, 255});

        DrawText("Real Engine", 40, 40, 40, RAYWHITE);
        DrawText("Version 0.1.0", 40, 95, 20, GRAY);

        DrawFPS(40, 140);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}

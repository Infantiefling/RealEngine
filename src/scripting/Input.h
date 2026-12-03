#pragma once
#include "raylib.h"
#include <bitset>

namespace real
{
    struct InputFrame
    {
        static constexpr int keyCount = 512, buttonCount = 7;
        using Buttons = std::bitset<keyCount + buttonCount>;
        bool focused = false;
        Buttons down, pressed, released;
        Vector2 mouse{};
        static InputFrame Capture(bool focused, bool mouseInside, Vector2 mouse);
    };

    class Input
    {
    public:
        bool IsKeyDown(int key) const;
        bool IsKeyPressed(int key) const;
        bool IsKeyReleased(int key) const;
        bool IsMouseButtonDown(int button) const;
        bool IsMouseButtonPressed(int button) const;
        bool IsMouseButtonReleased(int button) const;
        Vector2 GetMousePosition() const;

    private:
        friend class SceneSession;
        void BeginFrame(const InputFrame& frame);
        void BeginStep();
        InputFrame m_Frame;
        InputFrame::Buttons m_PendingPressed, m_PendingReleased;
    };
}

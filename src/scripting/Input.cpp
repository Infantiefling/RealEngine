#include "Input.h"

namespace real
{
    InputFrame InputFrame::Capture(bool focused, bool mouseInside, Vector2 mouse)
    {
        InputFrame frame;
        frame.focused = focused;
        if (!focused) return frame;
        frame.mouse = mouse;
        for (int key = KEY_SPACE; key <= KEY_KB_MENU; ++key)
        {
            frame.down[key] = ::IsKeyDown(key);
            frame.pressed[key] = ::IsKeyPressed(key);
            frame.released[key] = ::IsKeyReleased(key);
        }
        if (mouseInside)
            for (int button = 0; button < buttonCount; ++button)
            {
                frame.down[keyCount + button] = ::IsMouseButtonDown(button);
                frame.pressed[keyCount + button] = ::IsMouseButtonPressed(button);
                frame.released[keyCount + button] = ::IsMouseButtonReleased(button);
            }
        return frame;
    }

    void Input::BeginFrame(const InputFrame& frame)
    {
        m_Frame = frame.focused ? frame : InputFrame{};
        if (!frame.focused) { m_PendingPressed.reset(); m_PendingReleased.reset(); }
        m_PendingPressed |= m_Frame.pressed;
        m_PendingReleased |= m_Frame.released;
    }

    void Input::BeginStep()
    {
        m_Frame.pressed = m_PendingPressed;
        m_Frame.released = m_PendingReleased;
        m_PendingPressed.reset();
        m_PendingReleased.reset();
    }

    bool Input::IsKeyDown(int key) const { return key >= 0 && key < InputFrame::keyCount && m_Frame.down[key]; }

    bool Input::IsKeyPressed(int key) const { return key >= 0 && key < InputFrame::keyCount && m_Frame.pressed[key]; }

    bool Input::IsKeyReleased(int key) const { return key >= 0 && key < InputFrame::keyCount && m_Frame.released[key]; }

    bool Input::IsMouseButtonDown(int button) const { return button >= 0 && button < InputFrame::buttonCount && m_Frame.down[InputFrame::keyCount + button]; }

    bool Input::IsMouseButtonPressed(int button) const { return button >= 0 && button < InputFrame::buttonCount && m_Frame.pressed[InputFrame::keyCount + button]; }

    bool Input::IsMouseButtonReleased(int button) const { return button >= 0 && button < InputFrame::buttonCount && m_Frame.released[InputFrame::keyCount + button]; }

    Vector2 Input::GetMousePosition() const { return m_Frame.mouse; }
}

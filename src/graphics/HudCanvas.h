#pragma once
#include "raylib.h"
#include <string>

namespace real
{
    class HudCanvas
    {
    public:
        explicit HudCanvas(Vector2 size) : m_Size(size) {}

        Vector2 Size() const { return m_Size; }
        void Text(Vector2 position, const std::string& text, int size, Color color) const;
        void Rect(Rectangle bounds, Color color) const;
        void Progress(Rectangle bounds, float fraction, Color track, Color fill) const;
    private:
        Vector2 m_Size;
    };
}

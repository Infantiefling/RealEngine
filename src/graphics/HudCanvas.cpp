#include "HudCanvas.h"
#include <algorithm>

namespace real
{
    void HudCanvas::Text(Vector2 position, const std::string& text, int size, Color color) const
    {
        DrawText(text.c_str(),static_cast<int>(position.x),static_cast<int>(position.y),size,color);
    }

    void HudCanvas::Rect(Rectangle bounds, Color color) const { DrawRectangleRec(bounds,color); }

    void HudCanvas::Progress(Rectangle bounds, float fraction, Color track, Color fill) const
    {
        Rect(bounds,track);
        bounds.width *= std::clamp(fraction,0.f,1.f);
        Rect(bounds,fill);
    }
}

#pragma once

#include "EditorPanel.h"

namespace real
{
    class ViewportPanel : public EditorPanel
    {
    public:
        ViewportPanel();

    protected:
        void DrawContent() override;
    };
}

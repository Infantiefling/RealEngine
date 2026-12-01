#pragma once

#include "EditorPanel.h"

namespace real
{
    class ConsolePanel : public EditorPanel
    {
    public:
        ConsolePanel();

    protected:
        void DrawContent() override;
    };
}

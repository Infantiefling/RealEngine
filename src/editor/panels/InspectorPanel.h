#pragma once

#include "EditorPanel.h"

namespace real
{
    class InspectorPanel : public EditorPanel
    {
    public:
        InspectorPanel();

    protected:
        void DrawContent() override;
    };
}

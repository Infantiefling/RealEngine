#pragma once
#include "EditorPanel.h"

namespace real
{
    class HierarchyPanel : public EditorPanel
    {
    public:
        HierarchyPanel();

    protected:
        void DrawContent() override;
    };
}

#pragma once

#include "EditorPanel.h"

namespace real
{
    class ProjectPanel : public EditorPanel
    {
    public:
        ProjectPanel();

    protected:
        void DrawContent() override;
    };
}

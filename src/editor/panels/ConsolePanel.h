#pragma once

#include "EditorPanel.h"
#include "../EditorContext.h"

namespace real
{
    class ConsolePanel : public EditorPanel
    {
    public:
        explicit ConsolePanel(const EditorContext& context);

    protected:
        void DrawContent() override;
    private:
        const EditorContext& m_Context;
    };
}

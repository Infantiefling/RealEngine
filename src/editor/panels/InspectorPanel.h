#pragma once
#include "EditorPanel.h"
#include "../EditorContext.h"

namespace real
{
    class InspectorPanel : public EditorPanel
    {
    public:
        explicit InspectorPanel(EditorContext& context);

    protected:
        void DrawContent() override;

    private:
        EditorContext& m_Context;
    };
}

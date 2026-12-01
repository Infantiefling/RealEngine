#pragma once
#include "../scene/Scene.h"

namespace real
{
    struct EditorContext
    {
        Scene& scene;
        std::optional<EntityId> selected;
    };
}

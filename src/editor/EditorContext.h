#pragma once
#include "scene/SceneSession.h"
#include <filesystem>

namespace real
{
    struct EditorContext
    {
        SceneSession& session;
        std::optional<EntityId> selected;
        bool dirty = false;
        std::filesystem::path openRequest;
        std::vector<std::string> messages;
        InputFrame gameInput;

        Scene& GetScene() const { return session.GetActiveScene(); }
    };
}

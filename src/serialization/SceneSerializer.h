#pragma once
#include "scene/Scene.h"
#include <filesystem>

namespace real
{
    class SceneSerializer
    {
    public:
        // Пустая строка означает успех. При ошибке Load сохраняет исходную сцену.
        static std::string Save(const Scene& scene, const std::filesystem::path& path);
        static std::string Load(Scene& scene, const std::filesystem::path& path);
    };
}

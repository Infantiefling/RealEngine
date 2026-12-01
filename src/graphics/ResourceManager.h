#pragma once
#include "raylib.h"
#include <filesystem>
#include <unordered_map>
#include <string>

namespace real
{
    class ResourceManager
    {
    public:
        explicit ResourceManager(std::filesystem::path root);
        ResourceManager(const ResourceManager&) = delete;
        ResourceManager& operator=(const ResourceManager&) = delete;
        ~ResourceManager();
        static std::filesystem::path FindAssetRoot();
        const std::filesystem::path& GetRoot() const;
        Texture2D GetTexture(const std::string& relativePath);
        void Clear();
    private:
        std::filesystem::path m_Root;
        std::unordered_map<std::filesystem::path, Texture2D> m_Textures;
    };
}

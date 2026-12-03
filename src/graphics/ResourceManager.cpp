#include "ResourceManager.h"
#include <fstream>
#include <algorithm>
#include <cctype>
#include <limits>
#include <vector>

namespace real
{
    namespace fs = std::filesystem;
    ResourceManager::ResourceManager(fs::path root) : m_Root(fs::weakly_canonical(root)) {}

    ResourceManager::~ResourceManager() { Clear(); }

    const fs::path& ResourceManager::GetRoot() const { return m_Root; }

    fs::path ResourceManager::FindAssetRoot()
    {
        auto base = fs::path(GetApplicationDirectory()).lexically_normal();
        std::error_code error;
        for (auto dir = base; ; dir = dir.parent_path())
        {
            if (fs::is_directory(dir / "assets", error)) return dir / "assets";
            if (dir == dir.root_path() || dir.empty()) break;
        }
        return base / "assets";
    }

    Texture2D ResourceManager::GetTexture(const std::string& relativePath)
    {
        fs::path key;
        try
        {
            key = fs::path(std::u8string(relativePath.begin(),relativePath.end())).lexically_normal();
        }
        catch (const fs::filesystem_error&) { return {}; }
        if (key.empty() || key.has_root_path() || *key.begin() == "..") return {};
        if (auto it = m_Textures.find(key); it != m_Textures.end()) return it->second;
        Texture2D texture{};
        std::error_code error;
        const auto resolved = fs::weakly_canonical(m_Root / key, error);
        if (!error)
        {
            const auto relative = resolved.lexically_relative(m_Root.lexically_normal());
            if (!relative.empty() && *relative.begin() != "..")
            {
                std::ifstream file(resolved, std::ios::binary | std::ios::ate);
                const auto length = file.tellg();
                if (length > 0 && length <= std::numeric_limits<int>::max())
                {
                    std::vector<unsigned char> bytes(static_cast<size_t>(length));
                    file.seekg(0);
                    if (file.read(reinterpret_cast<char*>(bytes.data()), bytes.size()))
                    {
                        auto ext = key.extension().u8string();
                        std::string format(ext.begin(),ext.end());
                        std::transform(format.begin(),format.end(),format.begin(),[](unsigned char c) { return std::tolower(c); });
                        auto image = LoadImageFromMemory(format.c_str(), bytes.data(), static_cast<int>(bytes.size()));
                        if (IsImageValid(image)) texture = LoadTextureFromImage(image);
                        UnloadImage(image);
                    }
                }
            }
        }
        m_Textures.emplace(key, texture);
        return texture;
    }

    void ResourceManager::Clear()
    {
        for (const auto& [path, texture] : m_Textures)
            if (texture.id) UnloadTexture(texture);
        m_Textures.clear();
    }
}

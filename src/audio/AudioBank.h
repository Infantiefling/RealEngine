#pragma once
#include "raylib.h"
#include <filesystem>
#include <map>
#include <vector>

namespace real
{
    class AudioBank
    {
    public:
        explicit AudioBank(std::filesystem::path root);
        ~AudioBank();
        AudioBank(const AudioBank&) = delete;
        AudioBank& operator=(const AudioBank&) = delete;
        bool PlaySoundEffect(const std::string& path, float volume = 1);
        bool PlayMusic(const std::string& path, float volume = 1);
        void Update();
        void Stop();
    private:
        std::filesystem::path m_Root;
        std::map<std::string,Sound> m_Sounds;
        std::vector<unsigned char> m_MusicBytes;
        Music m_Music{};
        bool m_TriedDevice = false, m_OwnsDevice = false;
        bool Ready();
        std::vector<unsigned char> Read(const std::string& path) const;
    };
}

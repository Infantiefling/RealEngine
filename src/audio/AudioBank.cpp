#include "AudioBank.h"
#include <algorithm>
#include <fstream>
#include <limits>

namespace real
{
    AudioBank::AudioBank(std::filesystem::path root) : m_Root(std::move(root)) {}

    bool AudioBank::Ready()
    {
        if (IsAudioDeviceReady()) return true;
        if (m_TriedDevice || !IsWindowReady()) return false;

        m_TriedDevice = true;
        InitAudioDevice();
        m_OwnsDevice = IsAudioDeviceReady();
        return m_OwnsDevice;
    }

    std::vector<unsigned char> AudioBank::Read(const std::string& path) const
    {
        std::filesystem::path relative(std::u8string(path.begin(),path.end()));
        if (m_Root.empty() || relative.has_root_path()) return {};

        std::error_code ec;
        auto resolved = std::filesystem::weakly_canonical(m_Root / relative,ec);
        auto key = resolved.lexically_relative(m_Root);
        if (ec || key.empty() || *key.begin() == "..") return {};

        std::ifstream file(resolved,std::ios::binary | std::ios::ate);
        auto length = file.tellg();
        if (length <= 0 || length > std::numeric_limits<int>::max()) return {};

        std::vector<unsigned char> bytes(static_cast<size_t>(length));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char*>(bytes.data()),length)) return {};
        return bytes;
    }

    bool AudioBank::PlaySoundEffect(const std::string& path, float volume)
    {
        if (!Ready()) return false;
        auto it = m_Sounds.find(path);

        if (it == m_Sounds.end())
        {
            auto bytes = Read(path);
            if (bytes.empty()) return false;
            auto wave = LoadWaveFromMemory(GetFileExtension(path.c_str()),bytes.data(),static_cast<int>(bytes.size()));
            if (!IsWaveValid(wave)) return false;
            auto sound = LoadSoundFromWave(wave);
            UnloadWave(wave);
            if (!IsSoundValid(sound)) return false;
            it = m_Sounds.emplace(path,sound).first;
        }

        SetSoundVolume(it->second,std::clamp(volume,0.f,1.f));
        PlaySound(it->second);
        return true;
    }

    bool AudioBank::PlayMusic(const std::string& path, float volume)
    {
        if (!Ready()) return false;
        auto bytes = Read(path);
        if (bytes.empty()) return false;

        auto stream = LoadMusicStreamFromMemory(GetFileExtension(path.c_str()),bytes.data(),static_cast<int>(bytes.size()));
        if (!IsMusicValid(stream)) return false;

        if (IsMusicValid(m_Music)) UnloadMusicStream(m_Music);
        m_MusicBytes.swap(bytes);
        m_Music = stream;
        m_Music.looping = true;

        SetMusicVolume(m_Music,std::clamp(volume,0.f,1.f));
        PlayMusicStream(m_Music);
        return true;
    }

    void AudioBank::Update() { if (IsMusicValid(m_Music)) UpdateMusicStream(m_Music); }

    void AudioBank::Stop()
    {
        if (IsMusicValid(m_Music)) UnloadMusicStream(m_Music);
        m_Music = {};
        m_MusicBytes.clear();

        for (auto& [path,sound] : m_Sounds) StopSound(sound);
    }

    AudioBank::~AudioBank()
    {
        Stop();
        for (auto& [path,sound] : m_Sounds) UnloadSound(sound);
        if (m_OwnsDevice) CloseAudioDevice();
    }
}

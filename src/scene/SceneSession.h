#pragma once
#include "scripting/ScriptSystem.h"

namespace real
{
    class SceneSession
    {
    public:
        void Start();
        void DrawHud(Vector2 size);
        void Stop();
        bool IsPlaying() const;
        Scene& GetActiveScene();
        Scene& GetEditScene();
        void Update(float deltaTime, const InputFrame& frame = {});
        PhysicsSystem* GetPhysics();
        ScriptRegistry& GetRegistry();
        void SetAssetRoot(std::filesystem::path root);
        std::vector<std::string> TakeMessages();
        unsigned long long GetGeneration() const;
    private:
        void BeginRuntime();
        void ApplyRequest(const std::filesystem::path& path);
        Scene m_Edit;
        ScriptRegistry m_Registry;
        Input m_Input;
        std::vector<std::string> m_Messages;
        std::filesystem::path m_AssetRoot;
        unsigned long long m_Generation = 0;
        std::optional<Scene> m_LoadedLevel;
        std::optional<AudioBank> m_Audio;
        unsigned m_RestartCount = 0;
        std::optional<Scene> m_Runtime;
        std::optional<PhysicsSystem> m_Physics;
        std::optional<ScriptSystem> m_Scripts;
    };
}

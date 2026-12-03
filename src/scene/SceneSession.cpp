#include "SceneSession.h"
#include "serialization/SceneSerializer.h"
#include <utility>

namespace real
{
    void SceneSession::BeginRuntime()
    {
        m_Input = {};
        m_Runtime.emplace(m_LoadedLevel ? *m_LoadedLevel : m_Edit);
        m_Physics.emplace(*m_Runtime);

        if (!m_Audio) m_Audio.emplace(m_AssetRoot);
        m_Scripts.emplace(*m_Runtime, *m_Physics, m_Registry, m_Input, m_Messages, *m_Audio, m_RestartCount);

        ++m_Generation;
        m_Scripts->Start();
    }

    void SceneSession::Start() { if (!m_Runtime) BeginRuntime(); }

    void SceneSession::Stop()
    {
        m_Scripts.reset();
        m_Physics.reset();
        m_Runtime.reset();
        m_LoadedLevel.reset();
        m_Audio.reset();

        m_RestartCount = 0;
        m_Input = {};
    }

    void SceneSession::ApplyRequest(const std::filesystem::path& path)
    {
        if (!path.empty())
        {
            std::error_code ec;
            auto target = std::filesystem::weakly_canonical(m_AssetRoot / path, ec);
            auto relative = target.lexically_relative(m_AssetRoot);

            if (ec || m_AssetRoot.empty() || path.has_root_path() || relative.empty() || *relative.begin() == "..")
            {
                m_Messages.push_back("Load scene: expected a path inside assets");
                return;
            }

            Scene level;
            auto error = SceneSerializer::Load(level, target);
            if (!error.empty()) { m_Messages.push_back("Load scene: " + error); return; }

            m_LoadedLevel.emplace();
            m_LoadedLevel->Swap(level);
        }

        m_Scripts.reset();
        m_Physics.reset();
        m_Audio->Stop();

        m_RestartCount = path.empty() ? m_RestartCount + 1 : 0;
        BeginRuntime();
    }

    PhysicsSystem* SceneSession::GetPhysics() { return m_Physics ? &*m_Physics : nullptr; }

    bool SceneSession::IsPlaying() const { return m_Runtime.has_value(); }

    Scene& SceneSession::GetActiveScene() { return m_Runtime ? *m_Runtime : m_Edit; }

    Scene& SceneSession::GetEditScene() { return m_Edit; }

    ScriptRegistry& SceneSession::GetRegistry() { return m_Registry; }

    void SceneSession::SetAssetRoot(std::filesystem::path root) { m_AssetRoot = std::filesystem::weakly_canonical(root); }

    std::vector<std::string> SceneSession::TakeMessages() { return std::exchange(m_Messages, {}); }

    unsigned long long SceneSession::GetGeneration() const { return m_Generation; }

    void SceneSession::DrawHud(Vector2 size)
    {
        if (m_Scripts) m_Scripts->DrawHud(HudCanvas(size));
    }

    void SceneSession::Update(float deltaTime, const InputFrame& frame)
    {
        if (!m_Scripts) return;

        m_Audio->Update();
        m_Input.BeginFrame(frame);
        m_Scripts->Update(deltaTime);

        m_Physics->Update(deltaTime, [&](float dt)
        {
            m_Input.BeginStep();
            m_Scripts->FixedUpdate(dt);
        }, [&](std::span<const PhysicsEvent> events) { m_Scripts->Dispatch(events); });

        if (auto request = m_Scripts->TakeSceneRequest()) ApplyRequest(*request);
    }
}

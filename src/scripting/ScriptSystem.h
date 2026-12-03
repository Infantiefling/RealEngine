#pragma once
#include "ScriptRegistry.h"
#include <span>
#include <set>

namespace real
{
    class ScriptSystem
    {
    public:
        ScriptSystem(Scene& scene, PhysicsSystem& physics, const ScriptRegistry& registry,
            const Input& input, std::vector<std::string>& messages, AudioBank& audio, unsigned restartCount);
        ~ScriptSystem();
        ScriptSystem(const ScriptSystem&) = delete;
        ScriptSystem& operator=(const ScriptSystem&) = delete;
        void Start();
        void DrawHud(const HudCanvas& canvas);
        void Update(float dt);
        void FixedUpdate(float dt);
        void Dispatch(std::span<const PhysicsEvent> events);
        // Пустой путь в запросе означает перезапуск текущего уровня.
        std::optional<std::filesystem::path> TakeSceneRequest();
    private:
        friend class ScriptContext;
        struct Instance
        {
            std::string name;
            ScriptContext context;
            std::unique_ptr<Script> script;
            bool failed = false;
        };
        AudioBank& m_Audio;
        unsigned m_RestartCount;
        Scene& m_Scene;
        PhysicsSystem& m_Physics;
        const ScriptRegistry& m_Registry;
        const Input& m_Input;
        std::vector<std::string>& m_Messages;
        std::set<EntityId> m_Destroy;
        std::optional<std::filesystem::path> m_Request;
        std::map<EntityId, Instance> m_Instances;
        std::string Assigned(EntityId id) const;
        bool Runnable(EntityId id, const Instance& instance) const;
        void Sync();
        void Flush();
        void End(Instance& instance);
        void Deliver(EntityId id, PhysicsEventType type, ScriptContact contact);
        template<class F> void Guard(Instance& instance, const char* handler, F&& callback);
    };
}

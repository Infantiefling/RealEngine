#include "ScriptSystem.h"
#include <stdexcept>
#include <utility>

namespace real
{
    ScriptSystem::ScriptSystem(Scene& scene, PhysicsSystem& physics, const ScriptRegistry& registry,
        const Input& input, std::vector<std::string>& messages, AudioBank& audio, unsigned restartCount)
        : m_Audio(audio), m_RestartCount(restartCount), m_Scene(scene), m_Physics(physics), m_Registry(registry), m_Input(input), m_Messages(messages) {}

    template<class F>
    void ScriptSystem::Guard(Instance& instance, const char* handler, F&& callback)
    {
        auto report = [&](const char* reason)
        {
            instance.failed = true;
            m_Messages.push_back(instance.name + " [" + std::to_string(instance.context.Self()) +
                "] " + handler + ": " + reason);
        };

        try { callback(); }
        catch (const std::exception& error) { report(error.what()); }
        catch (...) { report("Unknown C++ exception"); }
    }

    std::string ScriptSystem::Assigned(EntityId id) const
    {
        auto* entity = m_Scene.FindEntity(id);
        if (!entity || !entity->IsActive() || !entity->HasComponent<ScriptComponent>()) return {};

        const auto& component = entity->GetComponent<ScriptComponent>();
        return component.enabled ? component.scriptName : std::string{};
    }

    bool ScriptSystem::Runnable(EntityId id, const Instance& instance) const
    {
        return instance.script && !instance.failed && instance.name == Assigned(id);
    }

    void ScriptSystem::End(Instance& instance)
    {
        if (instance.script) Guard(instance, "OnDestroy", [&] { instance.script->OnDestroy(); });
        instance.script.reset();
    }

    ScriptSystem::~ScriptSystem()
    {
        for (auto& [id, instance] : m_Instances) End(instance);
    }

    void ScriptSystem::Sync()
    {
        for (auto it = m_Instances.begin(); it != m_Instances.end();)
        {
            if (it->second.name == Assigned(it->first)) { ++it; continue; }
            End(it->second);
            it = m_Instances.erase(it);
        }

        // Снимок ID допускает создание объектов из OnStart.
        for (auto id : m_Scene.GetEntities())
        {
            if (m_Instances.contains(id)) continue;
            auto name = Assigned(id);
            if (name.empty()) continue;

            auto& slot = m_Instances.emplace(id, Instance{name, ScriptContext(*this,id)}).first->second;
            Guard(slot, "Create", [&]
            {
                slot.script = m_Registry.Create(name);
                if (!slot.script) throw std::runtime_error("Unregistered script");
                slot.script->m_Context = &slot.context;
            });

            if (slot.script) Guard(slot, "OnStart", [&] { slot.script->OnStart(); });
        }
    }

    void ScriptSystem::Flush()
    {
        auto pending = std::exchange(m_Destroy, {});
        for (auto root : pending)
        {
            if (!m_Scene.FindEntity(root)) continue;

            // Завершаем всю ветвь до удаления её компонентов.
            for (auto it = m_Instances.begin(); it != m_Instances.end();)
            {
                if (it->first != root && !m_Scene.IsDescendantOf(it->first,root)) { ++it; continue; }
                End(it->second);
                it = m_Instances.erase(it);
            }

            m_Scene.DestroyEntity(root);
        }
    }

    void ScriptSystem::DrawHud(const HudCanvas& canvas)
    {
        for (auto& [id, slot] : m_Instances)
            if (Runnable(id,slot)) Guard(slot,"OnDrawHud",[&] { slot.script->OnDrawHud(canvas); });
    }

    void ScriptSystem::Start() { Sync(); Flush(); }

    void ScriptSystem::Update(float dt)
    {
        Sync();
        for (auto& [id, slot] : m_Instances)
            if (Runnable(id, slot)) Guard(slot, "OnUpdate", [&] { slot.script->OnUpdate(dt); });
        Flush();
    }

    void ScriptSystem::FixedUpdate(float dt)
    {
        Sync();
        for (auto& [id, slot] : m_Instances)
            if (Runnable(id, slot)) Guard(slot, "OnFixedUpdate", [&] { slot.script->OnFixedUpdate(dt); });
        Flush();
    }

    void ScriptSystem::Deliver(EntityId id, PhysicsEventType type, ScriptContact contact)
    {
        auto it = m_Instances.find(id);
        if (it == m_Instances.end() || !Runnable(id,it->second)) return;
        auto& slot = it->second;

        using Handler = void (Script::*)(const ScriptContact&);
        struct Binding { const char* name; Handler handler; };
        static constexpr Binding handlers[] = {
            {"OnCollisionEnter", &Script::OnCollisionEnter}, {"OnCollisionStay", &Script::OnCollisionStay},
            {"OnCollisionExit", &Script::OnCollisionExit}, {"OnTriggerEnter", &Script::OnTriggerEnter},
            {"OnTriggerStay", &Script::OnTriggerStay}, {"OnTriggerExit", &Script::OnTriggerExit}
        };

        auto binding = handlers[static_cast<unsigned>(type)];
        Guard(slot, binding.name, [&] { ((*slot.script).*binding.handler)(contact); });
    }

    void ScriptSystem::Dispatch(std::span<const PhysicsEvent> events)
    {
        Sync();

        for (const auto& event : events)
        {
            Deliver(event.first, event.type, {event.second, event.normal});
            Deliver(event.second, event.type, {event.first, {-event.normal.x, -event.normal.y}});
        }

        Flush();
    }

    std::optional<std::filesystem::path> ScriptSystem::TakeSceneRequest()
    {
        return std::exchange(m_Request, {});
    }
}

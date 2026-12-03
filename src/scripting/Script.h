#pragma once
#include "ScriptContext.h"
#include "graphics/HudCanvas.h"

namespace real
{
    struct ScriptContact
    {
        EntityId other;
        Vector2 normal;
    };

    class Script
    {
    public:
        virtual ~Script() = default;
        virtual void OnStart() {}

        virtual void OnUpdate(float deltaTime) {}

        virtual void OnFixedUpdate(float fixedDeltaTime) {}

        virtual void OnCollisionEnter(const ScriptContact&) {}

        virtual void OnCollisionStay(const ScriptContact&) {}

        virtual void OnCollisionExit(const ScriptContact&) {}

        virtual void OnTriggerEnter(const ScriptContact&) {}

        virtual void OnTriggerStay(const ScriptContact&) {}

        virtual void OnTriggerExit(const ScriptContact&) {}

        virtual void OnDrawHud(const HudCanvas&) {}

        virtual void OnDestroy() {}
    protected:
        ScriptContext& Context() const;
    private:
        friend class ScriptSystem;
        ScriptContext* m_Context = nullptr;
    };
}

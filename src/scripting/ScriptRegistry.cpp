#include "ScriptRegistry.h"
#include <stdexcept>

namespace real
{
    ScriptContext& Script::Context() const
    {
        if (!m_Context) throw std::logic_error("Script context is available only during its runtime lifetime");
        return *m_Context;
    }

    bool ScriptRegistry::Contains(const std::string& name) const { return m_Factories.contains(name); }

    std::vector<std::string> ScriptRegistry::Names() const
    {
        std::vector<std::string> names;
        for (const auto& [name, factory] : m_Factories) names.push_back(name);
        return names;
    }

    std::unique_ptr<Script> ScriptRegistry::Create(const std::string& name) const
    {
        auto it = m_Factories.find(name);
        return it == m_Factories.end() ? nullptr : it->second();
    }
}

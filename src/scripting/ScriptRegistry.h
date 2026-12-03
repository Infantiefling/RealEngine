#pragma once
#include "Script.h"
#include <memory>
#include <map>

namespace real
{
    class ScriptRegistry
    {
    public:
        template<class T> bool Register(std::string name)
        {
            static_assert(std::is_base_of_v<Script, T>);
            return !name.empty() && m_Factories.emplace(std::move(name),
                +[]() -> std::unique_ptr<Script> { return std::make_unique<T>(); }).second;
        }
        bool Contains(const std::string& name) const;
        std::vector<std::string> Names() const;
        std::unique_ptr<Script> Create(const std::string& name) const;
    private:
        using Factory = std::unique_ptr<Script>(*)();
        std::map<std::string, Factory> m_Factories;
    };
}

#include "TypeDeclarations.hpp"
#include <utility>

namespace vm::compiler::registration
{
    const TypeDeclarations::Declaration* TypeDeclarations::find(const std::string& name) const
    {
        const auto it = firstByName.find(name);
        return it == firstByName.end() ? nullptr : &it->second;
    }

    void TypeDeclarations::add(const std::string& name, Declaration declaration)
    {
        firstByName.insert_or_assign(name, std::move(declaration));
    }

    void TypeDeclarations::forgetNodes()
    {
        for (auto& [name, declaration] : firstByName)
        {
            declaration.node = nullptr;
        }
    }
}

#pragma once

// MYT-718: what a parsed file says about lib/reflect: whether it is the file
// that declares the library's Class, and the types it declares. Header-only
// `inline`, so the language server (which lists its sources) shares it.

#include "../nodes/classes/ClassNode.hpp"
#include "../nodes/classes/FieldNode.hpp"
#include "../nodes/classes/InterfaceNode.hpp"
#include "../nodes/statements/ImportNode.hpp"
#include "../nodes/statements/ProgramNode.hpp"
#include "InterfaceShape.hpp"
#include "../../constants/StdlibContract.hpp"
#include "../../util/ReflectionLibraryErrors.hpp"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace ast::utils
{
    // By the field the engine writes, so a user's class named Class is not it.
    inline bool declaresReflectionClass(const nodes::statements::ProgramNode& program)
    {
        for (const auto& statement : program.getStatements())
        {
            const auto* cls = dynamic_cast<const nodes::classes::ClassNode*>(statement.get());
            if (!cls || cls->getClassName() != constants::stdlib::reflect::CLASS) continue;
            const auto& fields = cls->getFields();
            return std::any_of(fields.begin(), fields.end(), [](const auto& node)
            {
                const auto* field = dynamic_cast<const nodes::classes::FieldNode*>(node.get());
                return field && field->getName() == constants::stdlib::reflect::NATIVE_HANDLE;
            });
        }
        return false;
    }

    // The names `program` imports under an alias, by alias.
    inline InterfaceShape::Names importedNames(const nodes::statements::ProgramNode& program)
    {
        InterfaceShape::Names names;
        for (const auto& statement : program.getStatements())
        {
            const auto* import = dynamic_cast<const nodes::statements::ImportNode*>(statement.get());
            if (!import) continue;
            for (const auto& [original, alias] : import->getSymbolAliases()) names[alias] = original;
        }
        return names;
    }

    // The classes and interfaces `program` declares, from a parse that kept
    // import aliases as written. Annotation types are left out: they have a
    // namespace of their own.
    inline std::vector<util::DeclaredType> declaredTypes(const nodes::statements::ProgramNode& program)
    {
        std::vector<util::DeclaredType> types;
        const auto aliases = importedNames(program);
        const auto add = [&types](const std::string& name, const errors::SourceLocation& at, bool isInterface,
                                  std::string shape = {})
        {
            types.push_back({name, at.getFilename(), at.getLine(), at.getColumn(), isInterface, std::move(shape)});
        };
        for (const auto& statement : program.getStatements())
        {
            if (const auto* cls = dynamic_cast<const nodes::classes::ClassNode*>(statement.get()))
            {
                add(cls->getClassName(), cls->getLocation(), false);
            }
            else if (const auto* iface = dynamic_cast<const nodes::classes::InterfaceNode*>(statement.get()))
            {
                add(iface->getName(), iface->getLocation(), true, InterfaceShape::of(*iface, aliases));
            }
        }
        return types;
    }
}

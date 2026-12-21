#pragma once
#include <memory>
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    /**
     * MYT-498: the class the `extends` clause of `classNode` names.
     *
     * getParentClassName() keeps the clause as written ("Holder<Engine>"),
     * while classes are registered under their base name ("Holder"), so the
     * lookup strips the type arguments the way linking does
     * (ClassRegistrar_Linking). Null without a parent or when the parent is not
     * registered. Walk further up with ClassDefinition::getParentClass(), which
     * linking set at every level.
     */
    inline std::shared_ptr<runtimeTypes::klass::ClassDefinition> declaredParentClass(
        const environment::Environment& env, const ast::nodes::classes::ClassNode& classNode)
    {
        if (!classNode.hasParentClass())
        {
            return nullptr;
        }
        return env.findClass(::types::TypeConversionUtils::extractBaseTypeName(classNode.getParentClassName()));
    }
}

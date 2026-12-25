#include "InterfaceRedeclarationValidator.hpp"

#include <cstddef>
#include <utility>
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../analysis/InterfaceClauseCheck.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::registration
{
    using ast::nodes::classes::InterfaceNode;
    using ::types::TypeConversionUtils;

    namespace
    {
        std::string resolve(const std::string& type, const std::unordered_map<std::string, std::string>& bindings)
        {
            return ::types::TypeSubstitutionService().resolveGenericType(type, bindings);
        }

        std::string textOf(const ::types::UnifiedTypePtr& type)
        {
            return type ? type->toString() : "void";
        }

        std::string quoted(const std::string& type, bool isNullable)
        {
            return "'" + TypeConversionUtils::stripNullable(type) + (isNullable ? "?'" : "'");
        }

        ast::SourceLocation locationOf(const InterfaceNode& node, const runtimeTypes::klass::MethodSignature& method)
        {
            for (const auto& declared : node.getMethods())
            {
                const auto* function = dynamic_cast<const ast::FunctionNode*>(declared.get());
                if (function && function->getName() == method.name &&
                    function->getParameterCount() == method.parameters.size())
                {
                    return function->getLocation();
                }
            }
            return node.getLocation();
        }
    }

    InterfaceRedeclarationValidator::InterfaceRedeclarationValidator(
        std::shared_ptr<environment::Environment> environment)
        : environment(std::move(environment))
    {
    }

    void InterfaceRedeclarationValidator::validate(const InterfaceNode& node) const
    {
        const auto definition = environment->findInterface(node.getName());
        if (!definition || definition->getExtendedInterfaces().empty())
        {
            return;
        }
        if (const auto error = ::analysis::InterfaceClauseCheck::oneMethodPerCount(
                *environment, *definition, node.getLocation())) throw *error;
        for (const auto& ancestor : Ancestor::of(*environment, node.getName()))
        {
            for (const auto& inherited : ancestor.definition->getMethodSignatures())
            {
                // An interface has one method per name and parameter count.
                if (const auto* own = definition->findMethod(inherited.name, inherited.parameters.size()))
                {
                    const Pair pair = match(node, *own, ancestor, inherited);
                    requireParameters(pair);
                    requireReturnType(pair);
                }
            }
        }
    }

    InterfaceRedeclarationValidator::Pair InterfaceRedeclarationValidator::match(
        const InterfaceNode& node, const Signature& own, const Ancestor& ancestor, const Signature& inherited)
    {
        const Pair pair{node, own, ancestor, inherited, BoundSignature(own), BoundSignature(inherited, ancestor.bindings)};
        const size_t ownCount = own.genericParameters.size();
        const size_t inheritedCount = inherited.genericParameters.size();
        if (ownCount != inheritedCount)
        {
            fail(pair, "declares", std::to_string(ownCount) + " type parameter(s)", std::to_string(inheritedCount));
        }
        return pair;
    }

    void InterfaceRedeclarationValidator::requireParameters(const Pair& pair)
    {
        for (size_t i = 0; i < pair.own.parameters.size(); ++i)
        {
            const auto& own = pair.boundOwn.parameter(i);
            const auto& inherited = pair.boundInherited.parameter(i);
            if (own.name != inherited.name || (inherited.isNullable && !own.isNullable))
            {
                const std::string required = resolve(textOf(pair.inherited.parameters[i].second), pair.ancestor.bindings);
                fail(pair, "has parameter " + std::to_string(i + 1) + " of type",
                     quoted(textOf(pair.own.parameters[i].second), own.isNullable),
                     quoted(required, inherited.isNullable));
            }
        }
    }

    void InterfaceRedeclarationValidator::requireReturnType(const Pair& pair)
    {
        const auto& own = pair.boundOwn.returnType();
        const auto& inherited = pair.boundInherited.returnType();
        if (own.name != inherited.name || (own.isNullable && !inherited.isNullable))
        {
            const std::string required = resolve(textOf(pair.inherited.returnType), pair.ancestor.bindings);
            fail(pair, "has return type", quoted(textOf(pair.own.returnType), own.isNullable),
                 quoted(required, inherited.isNullable));
        }
    }

    void InterfaceRedeclarationValidator::fail(const Pair& pair, const std::string& what, const std::string& declared,
                                               const std::string& required)
    {
        throw errors::TypeException(
            "Method '" + pair.own.name + "' in interface '" + pair.node.getName() + "' " + what + " " + declared +
                " but the interface '" + pair.ancestor.type + "' it extends requires " + required,
            locationOf(pair.node, pair.own));
    }
}

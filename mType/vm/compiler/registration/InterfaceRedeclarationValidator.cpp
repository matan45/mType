#include "InterfaceRedeclarationValidator.hpp"

#include <cstddef>
#include <unordered_set>
#include <utility>
#include "../types/SupertypeProjector.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../environment/registry/OverrideSignature.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::registration
{
    using ast::nodes::classes::InterfaceNode;
    using runtimeTypes::klass::OverrideSignature;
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

        // Whether `type`, declared with or without `?`, is nullable once bound.
        bool nullable(bool declared, const std::string& type,
                      const std::unordered_map<std::string, std::string>& bindings)
        {
            return declared || TypeConversionUtils::isNullableType(resolve(type, bindings));
        }

        bool sameType(const std::string& own, const std::unordered_map<std::string, std::string>& ownBindings,
                      const std::string& inherited,
                      const std::unordered_map<std::string, std::string>& inheritedBindings)
        {
            return OverrideSignature::ignoringNullability(resolve(own, ownBindings)) ==
                   OverrideSignature::ignoringNullability(resolve(inherited, inheritedBindings));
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
        for (const auto& ancestor : ancestorsOf(node.getName()))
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

    std::vector<InterfaceRedeclarationValidator::Ancestor> InterfaceRedeclarationValidator::ancestorsOf(
        const std::string& interfaceName) const
    {
        const types::SupertypeProjector projector(*environment);
        const ::types::TypeSubstitutionService substitution;
        std::vector<Ancestor> ancestors;
        std::unordered_set<std::string> seen;
        std::vector<std::string> pending = projector.substitutedSupertypes(interfaceName, {});
        for (size_t i = 0; i < pending.size(); ++i)
        {
            const std::string type = pending[i];
            const std::string baseName = substitution.extractBaseTypeName(type);
            const auto definition = environment->findInterface(baseName);
            if (!definition || !seen.insert(TypeConversionUtils::canonicalTypeName(type)).second)
            {
                continue;
            }
            // A raw `extends Source` leaves the parameters as declared.
            const Bindings bindings =
                projector.bindParameters(baseName, substitution.extractTypeArguments(type)).value_or(Bindings{});
            ancestors.push_back({type, definition, bindings});
            for (auto& supertype : projector.substitutedSupertypes(baseName, bindings))
            {
                pending.push_back(std::move(supertype));
            }
        }
        return ancestors;
    }

    InterfaceRedeclarationValidator::Pair InterfaceRedeclarationValidator::match(
        const InterfaceNode& node, const Signature& own, const Ancestor& ancestor, const Signature& inherited)
    {
        Pair pair{node, own, ancestor, inherited, {}, ancestor.bindings};
        const size_t ownCount = own.genericParameters.size();
        const size_t inheritedCount = inherited.genericParameters.size();
        if (ownCount != inheritedCount)
        {
            fail(pair, "declares", std::to_string(ownCount) + " type parameter(s)", std::to_string(inheritedCount));
        }
        for (size_t i = 0; i < ownCount; ++i)
        {
            const std::string position = "#" + std::to_string(i);
            pair.ownBindings[own.genericParameters[i].name] = position;
            pair.inheritedBindings[inherited.genericParameters[i].name] = position;
        }
        return pair;
    }

    void InterfaceRedeclarationValidator::requireParameters(const Pair& pair)
    {
        for (size_t i = 0; i < pair.own.parameters.size(); ++i)
        {
            const std::string own = textOf(pair.own.parameters[i].second);
            const std::string inherited = textOf(pair.inherited.parameters[i].second);
            const bool takesNull = nullable(pair.own.isParameterNullable(i), own, pair.ownBindings);
            const bool mustTakeNull =
                nullable(pair.inherited.isParameterNullable(i), inherited, pair.inheritedBindings);
            if (!sameType(own, pair.ownBindings, inherited, pair.inheritedBindings) || (mustTakeNull && !takesNull))
            {
                const std::string required = resolve(inherited, pair.ancestor.bindings);
                fail(pair, "has parameter " + std::to_string(i + 1) + " of type", quoted(own, takesNull),
                     quoted(required, mustTakeNull));
            }
        }
    }

    void InterfaceRedeclarationValidator::requireReturnType(const Pair& pair)
    {
        const std::string own = textOf(pair.own.returnType);
        const std::string inherited = textOf(pair.inherited.returnType);
        const bool ownNullable = nullable(pair.own.returnNullable, own, pair.ownBindings);
        const bool inheritedNullable = nullable(pair.inherited.returnNullable, inherited, pair.inheritedBindings);
        if (!sameType(own, pair.ownBindings, inherited, pair.inheritedBindings) ||
            (ownNullable && !inheritedNullable))
        {
            const std::string required = resolve(inherited, pair.ancestor.bindings);
            fail(pair, "has return type", quoted(own, ownNullable), quoted(required, inheritedNullable));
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

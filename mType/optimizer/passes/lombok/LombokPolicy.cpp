#include "LombokPolicy.hpp"
#include "LombokAstBuilders.hpp"
#include "LombokTypeText.hpp"

#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../shared/ClassShapePolicy.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

#include <cstddef>
#include <memory>
#include <string>

namespace optimizer::passes::lombok
{
    using ast::nodes::classes::ConstructorNode;
    using ast::nodes::classes::FieldNode;
    using ast::nodes::classes::MethodNode;
    using detail::Bindings;
    using detail::substituteText;
    using detail::typeArgumentsOf;
    using detail::typeFromText;

    bool LombokPolicy::isShapeSkippable(const ast::ClassNode* node)
    {
        return shared::isSkippableShape(node);
    }

    bool LombokPolicy::hasMethod(const ast::ClassNode* node, const std::string& name, size_t arity)
    {
        return shared::hasMethod(node, name, arity);
    }

    bool LombokPolicy::hasConstructorWithSignature(
        const ast::ClassNode* node,
        const std::vector<value::ParameterType>& paramTypes)
    {
        for (const auto& ctorAst : node->getConstructors())
        {
            auto* ctor = dynamic_cast<const ConstructorNode*>(ctorAst.get());
            if (!ctor) continue;
            const auto& params = ctor->getParametersWithTypes();
            if (params.size() != paramTypes.size()) continue;

            bool allMatch = true;
            for (size_t i = 0; i < params.size(); ++i)
            {
                if (!(params[i].second == paramTypes[i]))
                {
                    allMatch = false;
                    break;
                }
            }
            if (allMatch) return true;
        }
        return false;
    }

    bool LombokPolicy::hasNoArgConstructor(const ast::ClassNode* node)
    {
        for (const auto& ctorAst : node->getConstructors())
        {
            auto* ctor = dynamic_cast<const ConstructorNode*>(ctorAst.get());
            if (!ctor) continue;
            if (ctor->getParameterCount() == 0) return true;
        }
        return false;
    }

    bool LombokPolicy::parentNeedsArguments(const ast::ClassNode* node, const ClassRegistry& registry,
                                            const environment::Environment& environment)
    {
        if (!node->hasParentClass()) return false;
        const std::string name = ::types::TypeConversionUtils::extractBaseTypeName(node->getParentClassName());
        if (const auto parent = registry.find(name); parent != registry.end())
        {
            return !parent->second->getConstructors().empty() && !hasNoArgConstructor(parent->second);
        }
        const auto library = environment.findClass(name);
        return library && !library->hasConstructorWithoutParameters();
    }

    std::vector<const ast::FieldNode*>
    LombokPolicy::collectOwnInstanceFields(const ast::ClassNode* node)
    {
        return shared::collectOwnInstanceFields(node);
    }

    namespace
    {
        // What `parent`'s type parameters stand for in `child`'s extends
        // clause, seen through `childBindings` (the bindings of `child`'s own
        // type parameters further down the chain).
        Bindings parentBindings(const ast::ClassNode* child, const ast::ClassNode* parent,
                                const Bindings& childBindings)
        {
            Bindings out;
            const auto args = typeArgumentsOf(child->getParentClassName());
            const auto& params = parent->getGenericParameters();
            for (size_t i = 0; i < params.size() && i < args.size(); ++i)
            {
                out[params[i].name] = substituteText(args[i], childBindings);
            }
            return out;
        }

        // `field` itself, or a copy whose type is seen through `bindings`.
        const ast::FieldNode* seenThrough(const ast::FieldNode* field, const Bindings& bindings,
                                          std::vector<std::unique_ptr<ast::FieldNode>>& substituted)
        {
            auto declared = field->getGenericType();
            if (bindings.empty() || !declared) return field;
            const std::string text = declared->toString();
            const std::string seen = substituteText(text, bindings);
            if (seen == text) return field;
            substituted.push_back(std::make_unique<FieldNode>(
                field->getName(), typeFromText(seen), nullptr, /*isStatic*/ false,
                field->getIsFinal(), field->getAccessModifier()));
            return substituted.back().get();
        }
    }

    std::vector<const ast::FieldNode*>
    LombokPolicy::collectInheritedInstanceFields(
        const ast::ClassNode* node, const ClassRegistry& registry,
        std::vector<std::unique_ptr<ast::FieldNode>>& substituted)
    {
        // Walk up collecting each ancestor's own fields, then reverse so the
        // ordering runs ancestor-first (matches constructor parameter order
        // where parent fields precede the child's own fields).
        std::vector<std::vector<const ast::FieldNode*>> perLevel;
        const ast::ClassNode* current = node;
        Bindings bindings;
        while (current && current->hasParentClass())
        {
            // MYT-498: a generic parent ("Base<Engine>") is registered as Base.
            const std::string parentName =
                ::types::TypeConversionUtils::extractBaseTypeName(current->getParentClassName());
            if (parentName == "Object") break;
            auto it = registry.find(parentName);
            if (it == registry.end()) break;   // cross-module parent: stop here.
            const ast::ClassNode* parent = it->second;
            bindings = parentBindings(current, parent, bindings);
            std::vector<const ast::FieldNode*> level;
            for (const auto* field : collectOwnInstanceFields(parent))
            {
                level.push_back(seenThrough(field, bindings, substituted));
            }
            perLevel.push_back(std::move(level));
            current = parent;
        }

        std::vector<const ast::FieldNode*> result;
        for (auto level = perLevel.rbegin(); level != perLevel.rend(); ++level)
        {
            for (const auto* f : *level) result.push_back(f);
        }
        return result;
    }

    std::vector<value::ParameterType> LombokPolicy::toParameterTypes(
        const std::vector<const ast::FieldNode*>& fields)
    {
        std::vector<value::ParameterType> types;
        types.reserve(fields.size());
        for (const auto* field : fields)
        {
            types.push_back(detail::fieldToParameterType(field));
        }
        return types;
    }
}

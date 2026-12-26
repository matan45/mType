#include "TypedArgumentCompiler.hpp"
#include <cstddef>
#include "BoxUnboxing.hpp"
#include "ExpectedTypeScope.hpp"
#include "NumericWidening.hpp"
#include "../../../ast/GenericType.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        using ParameterList = std::vector<std::pair<std::string, value::ParameterType>>;

        // Declared type names; an instance method's leading `this` is skipped.
        std::vector<std::string> typeNames(const ParameterList& parameters, bool skipThis)
        {
            std::vector<std::string> names;
            for (size_t i = 0; i < parameters.size(); ++i)
            {
                if (i == 0 && skipThis && parameters[i].first == "this")
                {
                    continue;
                }
                names.push_back(::types::TypeConversionUtils::getTypeDisplayName(parameters[i].second));
            }
            return names;
        }

        // The parameter types of the only overload taking `argCount`
        // arguments; empty when there is none or several.
        template <typename Overloads>
        std::vector<std::string> singleMatch(const Overloads& overloads, size_t argCount, bool skipThis)
        {
            std::vector<std::string> match;
            size_t matches = 0;
            for (const auto& overload : overloads)
            {
                auto names = typeNames(overload->getParametersWithTypes(), skipThis);
                if (names.size() == argCount)
                {
                    ++matches;
                    match = std::move(names);
                }
            }
            return matches == 1 ? match : std::vector<std::string>{};
        }
    }

    void TypedArgumentCompiler::compile(CompilerContext& ctx, const Arguments& arguments,
                                        const std::vector<types::ExpectedParameter>& parameters, bool widens)
    {
        for (size_t i = 0; i < arguments.size(); ++i)
        {
            compileOne(ctx, arguments[i].get(), i < parameters.size() ? parameters[i] : types::ExpectedParameter{},
                       widens);
        }
    }

    void TypedArgumentCompiler::compileOne(CompilerContext& ctx, ast::ASTNode* argument,
                                           const types::ExpectedParameter& parameter, bool widens)
    {
        {
            ExpectedTypeScope scope(ctx, ExpectedTypeScope::forArgument(ctx, argument, parameter));
            ctx.typeInference.keepNullness(argument);
            ctx.typeInference.goDownTo(argument);
            argument->accept(ctx.visitor);
        }
        if (parameter.type.empty() || BoxUnboxing::boxTo(ctx, parameter.type, argument))
        {
            return;
        }
        BoxUnboxing::unboxTo(ctx, parameter.type, argument);  // MYT-649
        if (widens)
        {
            NumericWidening::widenTo(ctx, parameter.type, argument);
        }
    }

    std::vector<std::string> TypedArgumentCompiler::methodParameters(const ClassPtr& classDef, const std::string& name,
                                                                     size_t argCount)
    {
        for (auto current = classDef; current; current = current->getParentClass())
        {
            auto instanceOverloads = current->getAllInstanceMethodOverloads(name);
            auto staticOverloads = current->getAllStaticMethodOverloads(name);
            if (instanceOverloads.empty() && staticOverloads.empty())
            {
                continue;
            }
            auto fromInstance = singleMatch(instanceOverloads, argCount, true);
            auto fromStatic = singleMatch(staticOverloads, argCount, false);
            if (fromInstance.empty() == fromStatic.empty())
            {
                return {}; // none, or both kinds match: ambiguous
            }
            return fromInstance.empty() ? fromStatic : fromInstance;
        }
        return {};
    }

    std::vector<std::string> TypedArgumentCompiler::classNodeMethodParameters(ast::ClassNode* classNode,
                                                                              const std::string& name,
                                                                              size_t argCount, bool isStatic)
    {
        if (!classNode)
        {
            return {};
        }
        ast::nodes::classes::MethodNode* match = nullptr;
        size_t matches = 0;
        for (const auto& member : classNode->getMethods())
        {
            auto* method = dynamic_cast<ast::nodes::classes::MethodNode*>(member.get());
            if (method && method->getName() == name && method->getParameterCount() == argCount &&
                method->getIsStatic() == isStatic)
            {
                match = method;
                ++matches;
            }
        }
        std::vector<std::string> names;
        if (matches != 1)
        {
            return names;
        }
        for (const auto& [parameterName, type] : match->getGenericParameters())
        {
            names.push_back(type ? type->toString() : "");
        }
        return names;
    }
}

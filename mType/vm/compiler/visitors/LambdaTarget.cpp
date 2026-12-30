#include "LambdaTarget.hpp"
#include <algorithm>
#include <cstddef>
#include "GenericScopeHelper.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../types/TypeParameterRename.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../environment/registry/FunctionalMethod.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::visitors
{
    using runtimeTypes::klass::FunctionalMethod;
    using ::types::TypeConversionUtils;

    namespace
    {
        const std::string UNCHECKED = "auto";
    }

    std::optional<LambdaTarget> LambdaTarget::of(const CompilerContext& ctx, const ast::LambdaNode& lambda)
    {
        const auto expected = ctx.getCurrentExpectedTypeContext();
        // The `x` of `stream.map(x -> x * 2)` is known, only the `R` is not.
        const bool isPartlyOpen = !expected.isActive && isOpen(expected.expectedClassName) &&
            !TypeConversionUtils::hasArraySuffix(expected.expectedClassName);
        const bool isObject = expected.isActive && expected.expectedType == value::ValueType::OBJECT;
        const std::string name = TypeConversionUtils::extractBaseTypeName(expected.expectedClassName);
        const auto interfaceDef = isObject || isPartlyOpen ? ctx.env->findInterface(name) : nullptr;
        const auto method = interfaceDef ? FunctionalMethod::of(*ctx.env, *interfaceDef) : std::nullopt;
        if (!method || method->signature->parameters.size() != lambda.getParameters().size())
        {
            return std::nullopt;
        }
        LambdaTarget target;
        target.signature = method->signature;
        target.interfaceName = name;
        std::unordered_map<std::string, std::string> arguments;
        const auto types = ::types::TypeSubstitutionService().extractTypeArguments(expected.expectedClassName);
        const auto& parameters = interfaceDef->getGenericParameters();
        for (size_t i = 0; i < parameters.size() && i < types.size(); ++i)
        {
            arguments[parameters[i].name] = types[i];
        }
        target.bindings = method->isInherited ? method->bindingsFor(arguments) : arguments;
        return target;
    }

    std::string LambdaTarget::runtimeType(const CompilerContext& ctx)
    {
        const auto expected = ctx.getCurrentExpectedTypeContext();
        const std::string type = TypeConversionUtils::stripNullable(expected.expectedClassName);
        const std::string baseName = TypeConversionUtils::extractBaseTypeName(type);
        if (TypeConversionUtils::hasArraySuffix(type) || !ctx.env->findInterface(baseName))
        {
            return "";
        }
        return expected.isActive && namesKnownTypes(ctx, type) ? markTypeParameters(ctx, type) : baseName;
    }

    bool LambdaTarget::isOpen(const std::string& typeText)
    {
        return types::TypeParameterRename::isIn(typeText);
    }

    std::string LambdaTarget::resolve(const ::types::UnifiedTypePtr& type) const
    {
        return ::types::TypeSubstitutionService().resolveGenericType(type->toString(), bindings);
    }

    std::string LambdaTarget::returnType(const CompilerContext& ctx, const ast::LambdaNode& lambda) const
    {
        if (!signature->returnType)
        {
            return UNCHECKED;
        }
        std::string type = resolve(signature->returnType);
        const bool isPromise = ::types::BuiltinPromise::isNamedBy(type, ctx.env.get());
        const bool isAsync = lambda.getIsAsync();
        if (isAsync && !(isPromise && type.find('<') != std::string::npos))
        {
            return asyncReturnType(ctx, type, lambda);
        }
        if (!isKnownType(ctx, type))
        {
            // Of a Promise<T> with T not known here, that it is a Promise is.
            return isPromise && !isAsync ? "Promise" : UNCHECKED;
        }
        if (signature->returnNullable && !TypeConversionUtils::isNullableType(type))
        {
            type += "?";
        }
        return type;
    }

    std::string LambdaTarget::uncheckedReturnType() const
    {
        const std::string type = signature->returnType ? resolve(signature->returnType) : "";
        return TypeConversionUtils::hasArraySuffix(type) || namesOwnParameter(type) || isOpen(type) ? "" : type;
    }

    std::string LambdaTarget::asyncReturnType(const CompilerContext& ctx, const std::string& type,
                                              const ast::LambdaNode& lambda) const
    {
        if (type == "void")
        {
            return type;  // nobody waits for it
        }
        const std::string plainType = TypeConversionUtils::stripNullable(type);
        if (plainType != "Object" && isKnownType(ctx, plainType) &&
            !::types::BuiltinPromise::isNamedBy(plainType, ctx.env.get()))
        {
            throw errors::TypeException("An async lambda returns a Promise, but '" + signature->name + "' of '" +
                                            interfaceName + "' returns " + type,
                                        lambda.getLocation());
        }
        return UNCHECKED;
    }

    types::ExpectedTypeContext LambdaTarget::resultContext(const std::string& returnType, const ast::ASTNode* result)
    {
        const bool takesType = dynamic_cast<const ast::nodes::functions::FunctionCallNode*>(result) ||
            dynamic_cast<const ast::nodes::classes::MethodCallNode*>(result) ||
            dynamic_cast<const ast::nodes::expressions::TernaryExpNode*>(result);
        if (returnType.empty() || returnType == "void" || !takesType)
        {
            return types::ExpectedTypeContext::unknown();
        }
        const std::string type = TypeConversionUtils::stripNullable(returnType);
        if (TypeConversionUtils::hasArraySuffix(type))
        {
            return types::ExpectedTypeContext(value::ValueType::ARRAY, type);
        }
        const std::string box = types::boxOfPrimitive(TypeConversionUtils::stringToValueType(type));
        types::ExpectedTypeContext expected(value::ValueType::OBJECT, box.empty() ? type : box);
        expected.takesNull = TypeConversionUtils::isNullableType(returnType);
        return expected;
    }

    bool LambdaTarget::isKnownType(const CompilerContext& ctx, const std::string& typeText) const
    {
        const auto identifiers = TypeConversionUtils::typeIdentifiers(typeText);
        return !namesOwnParameter(typeText) &&
            std::all_of(identifiers.begin(), identifiers.end(), [&](const std::string& name) {
                return name == "Promise" || name == "void" || name == "Array" || isTypeParamInScope(ctx, name) ||
                    TypeConversionUtils::stringToValueType(name) != value::ValueType::OBJECT ||
                    ctx.env->findClass(name) || ctx.env->findInterface(name);
            });
    }

    bool LambdaTarget::namesOwnParameter(const std::string& typeText) const
    {
        const auto& own = signature->genericParameters;
        const auto identifiers = TypeConversionUtils::typeIdentifiers(typeText);
        return std::any_of(own.begin(), own.end(), [&](const auto& parameter) {
            return std::find(identifiers.begin(), identifiers.end(), parameter.name) != identifiers.end();
        });
    }
}

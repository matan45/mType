#include "LambdaTargetCheck.hpp"
#include <cstddef>
#include "GenericScopeHelper.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    void LambdaTargetCheck::require(const CompilerContext& ctx, const ast::LambdaNode& lambda)
    {
        const auto expected = ctx.getCurrentExpectedTypeContext();
        const std::string type = TypeConversionUtils::stripNullable(expected.expectedClassName);
        const bool isArray = TypeConversionUtils::hasArraySuffix(type);
        // A bare name in an open type may be a type parameter of the callee.
        if (type.empty() || (!expected.isActive && !isArray && type.find('<') == std::string::npos))
        {
            return;
        }
        const std::string baseName = TypeConversionUtils::extractBaseTypeName(type);
        const auto interfaceDef = isArray ? nullptr : ctx.env->findInterface(baseName);
        if (interfaceDef)
        {
            requireMethod(baseName, *interfaceDef, lambda);
            return;
        }
        const std::string kind = isArray ? "an array" : otherKind(ctx, type);
        if (!kind.empty())
        {
            throw errors::TypeException("A lambda needs a functional interface, but '" + type + "' is " + kind,
                                        lambda.getLocation());
        }
    }

    void LambdaTargetCheck::requireMethod(const std::string& interfaceName,
                                          const runtimeTypes::klass::InterfaceDefinition& interfaceDef,
                                          const ast::LambdaNode& lambda)
    {
        const auto* method = interfaceDef.isFunctionalInterface() ? interfaceDef.getFunctionalMethod() : nullptr;
        if (!method)
        {
            throw errors::TypeException(
                "Cannot assign lambda to non-functional interface '" + interfaceName + "'. " +
                    "Lambdas can only be assigned to interfaces with exactly one method. " +
                    "Interface '" + interfaceName + "' has " +
                    std::to_string(interfaceDef.getMethodSignatures().size()) + " methods. " +
                    "Consider using a functional interface (single method) or implement the interface explicitly.",
                lambda.getLocation());
        }
        const size_t given = lambda.getParameters().size();
        const size_t wanted = method->parameters.size();
        if (given != wanted)
        {
            throw errors::TypeException(
                "Lambda parameter count mismatch for interface '" + interfaceName + "'. " +
                    "Lambda has " + std::to_string(given) + " parameter(s) but interface method '" + method->name +
                    "' expects " + std::to_string(wanted) + " parameter(s).",
                lambda.getLocation());
        }
    }

    std::string LambdaTargetCheck::otherKind(const CompilerContext& ctx, const std::string& type)
    {
        if (isTypeParamInScope(ctx, type))
        {
            return "a type parameter";
        }
        if (TypeConversionUtils::stringToValueType(type) != value::ValueType::OBJECT)
        {
            return "a primitive type";
        }
        const bool isClass = type != "Object" &&
            (ctx.env->findClass(TypeConversionUtils::extractBaseTypeName(type)) ||
             ::types::BuiltinPromise::isNamedBy(type, ctx.env.get()));
        return isClass ? "a class" : "";
    }
}

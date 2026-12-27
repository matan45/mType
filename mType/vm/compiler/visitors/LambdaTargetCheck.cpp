#include "LambdaTargetCheck.hpp"
#include <cstddef>
#include "GenericScopeHelper.hpp"
#include "../types/TypeParameterRename.hpp"
#include "../../../environment/registry/FunctionalMethod.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using runtimeTypes::klass::FunctionalMethod;
    using ::types::TypeConversionUtils;

    void LambdaTargetCheck::require(const CompilerContext& ctx, const ast::LambdaNode& lambda)
    {
        const auto expected = ctx.getCurrentExpectedTypeContext();
        const std::string type =
            types::TypeParameterRename::undo(TypeConversionUtils::stripNullable(expected.expectedClassName));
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
            requireMethod(ctx, type, *interfaceDef, lambda);
            return;
        }
        const std::string kind = isArray ? "an array" : otherKind(ctx, type);
        if (!kind.empty())
        {
            throw errors::TypeException("A lambda needs a functional interface, but '" + type + "' is " + kind,
                                        lambda.getLocation());
        }
    }

    void LambdaTargetCheck::requireMethod(const CompilerContext& ctx, const std::string& interfaceName,
                                          const runtimeTypes::klass::InterfaceDefinition& interfaceDef,
                                          const ast::LambdaNode& lambda)
    {
        const auto functional = FunctionalMethod::of(*ctx.env, interfaceDef);
        if (!functional)
        {
            const bool inherits = !interfaceDef.getExtendedInterfaces().empty();
            throw errors::TypeException(
                "Cannot assign lambda to non-functional interface '" + interfaceName + "'. " +
                    "Lambdas can only be assigned to interfaces with exactly one method. " +
                    "Interface '" + interfaceName + "' has " +
                    std::to_string(FunctionalMethod::methodsOf(*ctx.env, interfaceDef).size()) + " methods" +
                    (inherits ? " (inherited ones included). " : ". ") +
                    "Consider using a functional interface (single method) or implement the interface explicitly.",
                lambda.getLocation());
        }
        const size_t given = lambda.getParameters().size();
        const size_t wanted = functional->signature->parameters.size();
        if (given != wanted)
        {
            throw errors::TypeException(
                "Lambda parameter count mismatch for interface '" + interfaceName + "'. " +
                    "Lambda has " + std::to_string(given) + " parameter(s) but interface method '" + functional->signature->name +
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

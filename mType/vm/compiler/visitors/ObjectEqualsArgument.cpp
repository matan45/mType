#include "ObjectEqualsArgument.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../types/DeclaredMethods.hpp"
#include "../types/TypeParameterSpelling.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        using ::types::TypeConversionUtils;
        constexpr const char* EQUALS = "equals";

        // Whether a parameter of this type takes the primitive: it is the
        // primitive, a wider one, its box, or a type parameter, which the
        // ordinary check reads.
        bool takesPrimitive(const environment::Environment& env, const std::string& parameterType,
                            value::ValueType primitive)
        {
            const std::string name = TypeConversionUtils::stripNullable(parameterType);
            const value::ValueType declared = TypeConversionUtils::stringToValueType(name);
            return declared == primitive ||
                   (declared == value::ValueType::FLOAT && primitive == value::ValueType::INT) ||
                   TypeConversionUtils::isBoxClassFor(primitive, name) ||
                   types::TypeParameterSpelling::isIn(env, name);
        }

        // An interface's own equals is checked against its signature. A type
        // that is not known proves nothing.
        bool mayTakePrimitive(CompilerContext& ctx, const std::string& type, value::ValueType primitive)
        {
            const std::string base = TypeConversionUtils::extractBaseTypeName(TypeConversionUtils::stripNullable(type));
            if (TypeConversionUtils::hasArraySuffix(TypeConversionUtils::stripNullable(type)))
            {
                return false;
            }
            auto classDef = ctx.env->findClass(base);
            if (!classDef)
            {
                return !ctx.env->findInterface(base) ||
                       types::DeclaredMethods::byInterface(*ctx.env, base, EQUALS, 1) ==
                           types::DeclaredMethods::Result::Yes;
            }
            for (; classDef; classDef = classDef->getParentClass())
            {
                for (const auto& method : classDef->getAllInstanceMethodOverloads(EQUALS))
                {
                    const auto& parameters = method->getUnifiedParameters();
                    if (parameters.size() == 1 && parameters[0].second &&
                        takesPrimitive(*ctx.env, parameters[0].second->toString(), primitive))
                    {
                        return true;
                    }
                }
            }
            return false;
        }
    }

    void ObjectEqualsArgument::require(CompilerContext& ctx, const std::string& receiverType,
                                       const std::string& methodName,
                                       const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
                                       const ast::SourceLocation& location)
    {
        if (methodName != EQUALS || arguments.size() != 1 || receiverType.empty())
        {
            return;
        }
        const value::ValueType argument = ctx.typeInference.inferExpressionType(arguments[0].get());
        const std::string box = types::boxOfPrimitive(argument);
        if (box.empty())
        {
            return;
        }
        std::vector<std::string> receivers{receiverType};
        if (const std::string name = TypeConversionUtils::stripNullable(receiverType); isTypeParamInScope(ctx, name))
        {
            receivers = typeParamBoundsInScope(ctx, name);
        }
        for (const auto& receiver : receivers)
        {
            if (mayTakePrimitive(ctx, receiver, argument))
            {
                return;
            }
        }
        throw errors::TypeException(
            "Method 'equals' parameter 1 expects Object but got " +
                TypeConversionUtils::getTypeDisplayName(argument) + ". Use its box class: new " + box + "(...).",
            location);
    }
}

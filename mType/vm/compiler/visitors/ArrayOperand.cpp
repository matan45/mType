#include "ArrayOperand.hpp"
#include <cstddef>
#include <string>
#include "GenericScopeHelper.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../types/DeclaredMethods.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    namespace
    {
        // The type of `operand` when it cannot be an array, else "".
        std::string typeWithoutElements(const CompilerContext& ctx, ast::ASTNode* operand)
        {
            const std::string className =
                TypeConversionUtils::stripNullable(ctx.typeInference.inferExpressionClassName(operand));
            const value::ValueType type = ctx.typeInference.inferExpressionType(operand);
            if (!types::boxOfPrimitive(type).empty())
            {
                return TypeConversionUtils::getTypeDisplayName(type);
            }
            const bool isArray = ctx.typeInference.staticArrayShape(operand) !=
                                 types::TypeInferenceEngine::ArrayShape::NotArray;
            return isArray || isTypeParamInScope(ctx, className) ? "" : className;
        }

        // A list or a map was meant to be read and written by its methods.
        std::string methodsInstead(const CompilerContext& ctx, const std::string& typeName)
        {
            using types::DeclaredMethods;
            const std::string baseName = TypeConversionUtils::extractBaseTypeName(typeName);
            const auto has = [&](const char* method, size_t argCount) {
                return DeclaredMethods::byClass(*ctx.env, baseName, method, argCount) == DeclaredMethods::Result::Yes ||
                       DeclaredMethods::byInterface(*ctx.env, baseName, method, argCount) == DeclaredMethods::Result::Yes;
            };
            if (!has("get", 1)) return "";
            const char* store = has("set", 2) ? " and set(...)" : has("put", 2) ? " and put(...)" : "";
            return std::string(". Use get(...)") + store;
        }
    }

    void ArrayOperand::compile(CompilerContext& ctx, ast::ASTNode* operand)
    {
        const std::string typeName = typeWithoutElements(ctx, operand);
        if (!typeName.empty())
        {
            throw errors::TypeException("Cannot index a value of type '" + typeName +
                                            "': only arrays have elements" + methodsInstead(ctx, typeName),
                                        operand->getLocation());
        }
        if (ctx.typeInference.inferExpressionNullable(operand))
        {
            throw errors::TypeException("Cannot index an array that may be null. Add a null check "
                                        "(if (x != null) { ... }) or change its declared type to non-nullable.",
                                        operand->getLocation());
        }
        operand->accept(ctx.visitor);
    }
}

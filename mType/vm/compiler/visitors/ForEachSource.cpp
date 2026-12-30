#include "ForEachSource.hpp"

#include <optional>
#include "BoxUnboxing.hpp"
#include "GenericScopeHelper.hpp"
#include "NullableValueCheck.hpp"
#include "NumericWidening.hpp"
#include "OpenValueCheck.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../constants/StdlibContract.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors::foreachSource
{
    namespace
    {
        using ArrayShape = types::TypeInferenceEngine::ArrayShape;

        // An indexed element (`grid[1]`) or a call named toArray().
        bool hasArrayLikeShape(ast::ASTNode* collection)
        {
            if (dynamic_cast<ast::IndexAccessNode*>(collection) != nullptr)
            {
                return true;
            }
            auto* methodCall = ast::nodes::classes::methodCallOf(collection);
            return methodCall && methodCall->getMethodName() == ::constants::stdlib::iterable::TO_ARRAY;
        }
    }

    bool shapeSaysArray(CompilerContext& ctx, ast::ASTNode* collection)
    {
        return hasArrayLikeShape(collection) &&
               ctx.typeInference.staticArrayShape(collection) == ArrayShape::Array;
    }

    bool isUntyped(CompilerContext& ctx, ast::ASTNode* collection)
    {
        return hasArrayLikeShape(collection) &&
               ctx.typeInference.staticArrayShape(collection) == ArrayShape::Unknown;
    }

    namespace
    {
        // The element type of `arrayType` without its `?`; "" when unknown.
        std::string arrayElement(const std::string& arrayType)
        {
            using ::types::TypeConversionUtils;
            const std::string type = TypeConversionUtils::stripNullable(arrayType);
            return TypeConversionUtils::hasArraySuffix(type)
                ? TypeConversionUtils::stripNullable(TypeConversionUtils::peelArrayDimension(type)) : "";
        }

        value::ValueType valueTypeOf(const std::string& typeName)
        {
            return ::types::TypeConversionUtils::hasArraySuffix(typeName)
                ? value::ValueType::ARRAY : ::types::TypeConversionUtils::stringToValueType(typeName);
        }
    }

    void requireArrayElement(CompilerContext& ctx, const std::string& arrayType, ast::ForEachNode* node)
    {
        const std::string element = arrayElement(arrayType);
        if (element.empty())
        {
            return;
        }
        const std::string variable = ::types::TypeConversionUtils::stripNullable(
            node->getVariableTypeInfo().toString());
        ctx.typeValidator.validateAssignment(valueTypeOf(variable), variable, valueTypeOf(element), element,
                                             /*isNullValue*/ false, node->getLocation());
    }

    void convertArrayElement(CompilerContext& ctx, const std::string& arrayType, ast::ForEachNode* node)
    {
        const std::string element = arrayElement(arrayType);
        const value::ValueType variable = node->getVariableType();
        if (OpenValueCheck::convert(ctx, variable,
                                    arrayElement(ctx.typeInference.openTypeOf(node->getCollection())), node))
        {
            return;
        }
        BoxUnboxing::unboxTo(ctx, variable, node, valueTypeOf(element), element);
        if (variable == value::ValueType::FLOAT && element == "int")
        {
            NumericWidening::emitIntToFloat(ctx, node);
        }
    }

    std::string typeName(CompilerContext& ctx, ast::ASTNode* collection)
    {
        std::string name = ctx.typeInference.inferExpressionClassName(collection);
        if (name.empty())
        {
            if (auto* methodCall = ast::nodes::classes::methodCallOf(collection))
            {
                name = ctx.typeInference.declaredMethodCallReturnType(methodCall);
            }
        }
        return name;
    }

    std::string iterableBoundOfTypeParameter(CompilerContext& ctx, const std::string& sourceType,
                                             ast::ASTNode* node)
    {
        const std::string name = ::types::TypeConversionUtils::stripNullable(sourceType);
        if (!isTypeParamInScope(ctx, name))
        {
            return sourceType;
        }
        for (const auto& bound : typeParamConstraintsInScope(ctx, name))
        {
            if (ctx.typeValidator.projectedIterableElement(::types::TypeConversionUtils::stripNullable(bound)))
            {
                return bound;
            }
        }
        throw errors::TypeException(
            "Cannot use for-each loop on type '" + sourceType + "': the type parameter '" + name +
            "' is not bound to an Iterable. Declare it as '" + name + " extends Iterable<...>'",
            node->getLocation());
    }

    void requireNonNull(CompilerContext& ctx, ast::ASTNode* source)
    {
        if (ctx.typeInference.inferExpressionNullable(source))
        {
            throw errors::TypeException("Cannot iterate over a value that may be null. Add a null check "
                                        "(if (x != null) { ... }) or change its declared type to non-nullable.",
                                        source->getLocation());
        }
    }

    void requireNonNullElement(CompilerContext& ctx, const std::string& sourceType, const ast::ForEachNode& loop)
    {
        using ::types::TypeConversionUtils;
        const auto& variable = loop.getVariableTypeInfo();
        if (variable.isNullable || sourceType.empty())
        {
            return;
        }
        const std::string source = TypeConversionUtils::stripNullable(sourceType);
        const auto element = TypeConversionUtils::hasArraySuffix(source)
            ? std::optional<std::string>(source.substr(0, source.size() - 2))
            : ctx.typeValidator.projectedIterableElement(source);
        if (element)
        {
            NullableValueCheck::requireNonNullType(
                ctx, *element, variable.className.empty() ? variable.toString() : variable.className,
                loop.getLocation());
        }
    }
}

#include "ArrayLiteralRetype.hpp"
#include "ArrayLiteralElementType.hpp"
#include "CompilerContext.hpp"
#include <cstddef>
#include <memory>
#include <vector>
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        // Retype only when every element is a NewNode we can validate here:
        // silently retyping a literal with a variable or call element would
        // skip the type check for that element entirely. MYT-606: an empty
        // literal has nothing to check, so `Num[] e = []` takes the target
        // type (it used to be typed int[] and rejected).
        bool allElementsAreNew(const std::vector<std::unique_ptr<ast::ASTNode>>& elements)
        {
            for (const auto& element : elements)
            {
                if (!dynamic_cast<ast::NewNode*>(element.get()))
                {
                    return false;
                }
            }
            return true;
        }

        std::string mismatchMessage(const std::string& expected, const std::string& actual,
                                    const std::string& index)
        {
            return "Array literal type mismatch: expected '" + expected + "' but got '" + actual +
                   "' at index " + index;
        }
    }

    std::string retypeArrayLiteralForTarget(
        CompilerContext& ctx,
        ast::ASTNode* value,
        const std::string& targetClassName,
        const std::string& valueClassName,
        const ast::SourceLocation& location,
        const std::unordered_set<std::string>* openTypeParameters)
    {
        const types::TypeValidator& validator = ctx.typeValidator;
        auto* arrayLit = dynamic_cast<ast::nodes::expressions::ArrayLiteralNode*>(value);
        if (!arrayLit || !::types::TypeConversionUtils::hasArraySuffix(targetClassName))
        {
            return valueClassName;
        }

        if (auto mismatch = ArrayLiteralElementType(ctx).findMismatch(targetClassName, arrayLit,
                                                                      openTypeParameters))
        {
            throw errors::TypeException(
                mismatchMessage(mismatch->expected, mismatch->actual, mismatch->index), location);
        }

        // MYT-612: a literal is built as the target type whenever every
        // element fits it (ArrayLiteralElementType::choose), so that is its
        // static type too.
        if (ArrayLiteralElementType(ctx).takesTargetType(targetClassName, arrayLit))
        {
            return targetClassName;
        }
        const auto& elements = arrayLit->getElements();
        if (!allElementsAreNew(elements))
        {
            return valueClassName;
        }

        // MYT-600: the element of `Num[][]` is `Num[]` (one dimension peeled),
        // so `Num[][] g = [new Num(1)]` is rejected.
        std::string declaredElementType = ::types::TypeConversionUtils::peelArrayDimension(targetClassName);
        for (size_t i = 0; i < elements.size(); ++i)
        {
            auto* newNode = dynamic_cast<ast::NewNode*>(elements[i].get());
            std::string elementClass = newNode->getClassName();
            // MYT-600: the shared rule, so `Bx<Num>[] a = [new Bx<Tag>(...)]`
            // compares type arguments too (base names only, before).
            if (elementClass != declaredElementType &&
                validator.classifyObjectAssignment(declaredElementType, elementClass) !=
                    types::TypeValidator::ObjectAssignability::Ok)
            {
                throw errors::TypeException(
                    mismatchMessage(declaredElementType, elementClass, std::to_string(i)), location);
            }
        }
        return targetClassName;
    }

    std::optional<std::string> mismatchedArrayArgument(
        CompilerContext& ctx,
        ast::ASTNode* argument,
        const std::string& expectedType,
        const std::unordered_set<std::string>* calleeTypeParameters,
        const ast::SourceLocation& location)
    {
        std::string argClassName = ctx.typeInference.inferExpressionClassName(argument);
        if (argClassName.empty() || !::types::TypeConversionUtils::hasArraySuffix(argClassName))
        {
            return std::nullopt;
        }
        argClassName = retypeArrayLiteralForTarget(ctx, argument, expectedType,
                                                   argClassName, location, calleeTypeParameters);
        if (ctx.typeValidator.classifyObjectAssignment(expectedType, argClassName, calleeTypeParameters) ==
            types::TypeValidator::ObjectAssignability::Ok)
        {
            return std::nullopt;
        }
        return argClassName;
    }
}

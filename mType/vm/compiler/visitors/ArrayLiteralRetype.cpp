#include "ArrayLiteralRetype.hpp"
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
    }

    std::string retypeArrayLiteralForTarget(
        const types::TypeValidator& validator,
        ast::ASTNode* value,
        const std::string& targetClassName,
        const std::string& valueClassName,
        const ast::SourceLocation& location)
    {
        auto* arrayLit = dynamic_cast<ast::nodes::expressions::ArrayLiteralNode*>(value);
        if (!arrayLit || !::types::TypeConversionUtils::hasArraySuffix(targetClassName))
        {
            return valueClassName;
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
                    "Array literal type mismatch: expected '" + declaredElementType +
                    "' but got '" + elementClass + "' at index " + std::to_string(i),
                    location);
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
        argClassName = retypeArrayLiteralForTarget(ctx.typeValidator, argument, expectedType,
                                                   argClassName, location);
        if (ctx.typeValidator.classifyObjectAssignment(expectedType, argClassName, calleeTypeParameters) ==
            types::TypeValidator::ObjectAssignability::Ok)
        {
            return std::nullopt;
        }
        return argClassName;
    }
}

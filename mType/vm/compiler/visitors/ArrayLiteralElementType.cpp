#include "ArrayLiteralElementType.hpp"
#include <cstddef>
#include "GenericScopeHelper.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        using ::types::TypeConversionUtils;
        using ast::nodes::expressions::ArrayLiteralNode;

        std::string withoutSpaces(const std::string& typeName)
        {
            std::string result;
            result.reserve(typeName.size());
            for (char c : typeName)
            {
                if (c != ' ')
                {
                    result += c;
                }
            }
            return result;
        }

        // The primitive a box class holds ("Int" -> INT); VOID for any other.
        value::ValueType boxedPrimitive(const std::string& className)
        {
            if (className == "Int") return value::ValueType::INT;
            if (className == "Float") return value::ValueType::FLOAT;
            if (className == "Bool") return value::ValueType::BOOL;
            if (className == "String") return value::ValueType::STRING;
            return value::ValueType::VOID;
        }

        bool isNullLiteral(ast::ASTNode* node)
        {
            return vm::compiler::types::TypeInferenceEngine::isEffectivelyNullLiteral(node);
        }
    }

    ArrayLiteralElementType::ArrayLiteralElementType(CompilerContext& context)
        : ctx(context)
    {
    }

    bool ArrayLiteralElementType::isPrimitiveElement(const std::string& elementType)
    {
        return elementType == "int" || elementType == "float" ||
               elementType == "bool" || elementType == "string";
    }

    std::string ArrayLiteralElementType::choose(ArrayLiteralNode* literal) const
    {
        const std::string targetElement = expectedElementType();
        if (!targetElement.empty() && fitsTarget(targetElement, literal))
        {
            return targetElement;
        }
        const std::string inferred = fromElements(literal);
        // A literal headed for an object-typed array slot (`Int[]`, `Object[]`,
        // `T[]`) may later receive objects through it: never primitive storage.
        if (!targetElement.empty() && !isPrimitiveElement(targetElement) && isPrimitiveElement(inferred))
        {
            return "Object";
        }
        return inferred;
    }

    std::string ArrayLiteralElementType::expectedElementType() const
    {
        if (!ctx.hasExpectedTypeContext())
        {
            return "";
        }
        const std::string target = withoutSpaces(TypeConversionUtils::stripNullable(
            ctx.getCurrentExpectedTypeContext().expectedClassName));
        if (!TypeConversionUtils::hasArraySuffix(target))
        {
            return "";
        }
        return TypeConversionUtils::stripNullable(TypeConversionUtils::peelArrayDimension(target));
    }

    bool ArrayLiteralElementType::fitsTarget(const std::string& elementType, ArrayLiteralNode* literal) const
    {
        if (!isUsable(elementType, literal))
        {
            return false;
        }
        for (const auto& element : literal->getElements())
        {
            if (!elementFits(elementType, element.get()))
            {
                return false;
            }
        }
        return true;
    }

    std::string ArrayLiteralElementType::fromElements(ArrayLiteralNode* literal) const
    {
        bool allInt = true, allNumeric = true, allBool = true, allString = true, sameClass = true;
        std::string common;
        size_t nonNull = 0;
        for (const auto& element : literal->getElements())
        {
            if (isNullLiteral(element.get()))
            {
                allInt = allNumeric = allBool = allString = false;
                continue;
            }
            ++nonNull;
            const value::ValueType type = ctx.typeInference.inferExpressionType(element.get());
            allInt = allInt && type == value::ValueType::INT;
            allNumeric = allNumeric && (type == value::ValueType::INT || type == value::ValueType::FLOAT);
            allBool = allBool && type == value::ValueType::BOOL;
            allString = allString && type == value::ValueType::STRING;
            const bool isReference = type == value::ValueType::OBJECT || type == value::ValueType::ARRAY;
            const std::string className = isReference ? staticClassName(element.get()) : "";
            if (className.empty() || (!common.empty() && className != common))
            {
                sameClass = false;
            }
            common = className;
        }
        if (nonNull == 0) return "Object";
        if (allInt) return "int";
        if (allNumeric) return "float";
        if (allBool) return "bool";
        if (allString) return "string";
        if (sameClass && isUsable(common, literal) && nestedLiteralsFit(common, literal)) return common;
        return "Object";
    }

    // A nested literal compiles under `elementType` and takes its peeled type
    // only when it fits it; otherwise the row would not be an `elementType`
    // and replacing it would fail the outer array's row check.
    bool ArrayLiteralElementType::nestedLiteralFits(const std::string& elementType, ArrayLiteralNode* nested) const
    {
        return TypeConversionUtils::hasArraySuffix(elementType) &&
               fitsTarget(TypeConversionUtils::stripNullable(TypeConversionUtils::peelArrayDimension(elementType)),
                          nested);
    }

    bool ArrayLiteralElementType::nestedLiteralsFit(const std::string& elementType, ArrayLiteralNode* literal) const
    {
        for (const auto& element : literal->getElements())
        {
            auto* nested = dynamic_cast<ArrayLiteralNode*>(element.get());
            if (nested && !nestedLiteralFits(elementType, nested))
            {
                return false;
            }
        }
        return true;
    }

    bool ArrayLiteralElementType::elementFits(const std::string& elementType, ast::ASTNode* element) const
    {
        if (elementType == "Object")
        {
            return true;
        }
        if (isNullLiteral(element))
        {
            return !isPrimitiveElement(elementType);
        }
        if (isPrimitiveElement(elementType))
        {
            // Statically known only: a primitive array is not scanned by the GC.
            const value::ValueType target = TypeConversionUtils::stringToValueType(elementType);
            const value::ValueType type = ctx.typeInference.inferExpressionType(element);
            return type == target || (target == value::ValueType::FLOAT && type == value::ValueType::INT);
        }
        return objectElementFits(elementType, element);
    }

    bool ArrayLiteralElementType::objectElementFits(const std::string& elementType, ast::ASTNode* element) const
    {
        const value::ValueType type = ctx.typeInference.inferExpressionType(element);
        if (type == value::ValueType::VOID)
        {
            return true; // unknown: an object array accepts any value
        }
        if (auto* nested = dynamic_cast<ArrayLiteralNode*>(element))
        {
            return nestedLiteralFits(elementType, nested);
        }
        if (boxedPrimitive(elementType) == type)
        {
            return true; // a raw `1` in an `Int[]` literal is stored unboxed, as before
        }
        const std::string source = staticClassName(element);
        return source.empty() ||
               ctx.typeValidator.classifyObjectAssignment(elementType, source) ==
                   types::TypeValidator::ObjectAssignability::Ok;
    }

    bool ArrayLiteralElementType::isUsable(const std::string& elementType, ArrayLiteralNode* literal) const
    {
        return isConcrete(elementType) && genericElementsMatch(elementType, literal);
    }

    bool ArrayLiteralElementType::isConcrete(const std::string& typeName) const
    {
        const auto identifiers = TypeConversionUtils::typeIdentifiers(typeName);
        if (identifiers.empty())
        {
            return false;
        }
        for (const auto& identifier : identifiers)
        {
            if (isTypeParamInScope(ctx, identifier))
            {
                return false;
            }
            if (!isPrimitiveElement(identifier) && !ctx.env->findClass(identifier) &&
                !ctx.env->findInterface(identifier))
            {
                return false;
            }
        }
        return true;
    }

    bool ArrayLiteralElementType::genericElementsMatch(const std::string& elementType,
                                                       ArrayLiteralNode* literal) const
    {
        // Storing into a `Box<Int>` array compares the stored object's full
        // type name exactly, so only `new Box<Int>(...)` elements qualify.
        if (elementType.find('<') == std::string::npos || TypeConversionUtils::hasArraySuffix(elementType))
        {
            return true;
        }
        for (const auto& element : literal->getElements())
        {
            if (isNullLiteral(element.get()))
            {
                continue;
            }
            auto* newNode = dynamic_cast<ast::NewNode*>(element.get());
            if (!newNode || withoutSpaces(newNode->getClassName()) != elementType)
            {
                return false;
            }
        }
        return true;
    }

    std::string ArrayLiteralElementType::staticClassName(ast::ASTNode* element) const
    {
        return withoutSpaces(ctx.typeInference.inferExpressionClassName(element));
    }
}

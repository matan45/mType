#include "ArrayLiteralElementType.hpp"
#include <algorithm>
#include <cstddef>
#include "GenericScopeHelper.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/expressions/ArrayCreationNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        using ::types::TypeConversionUtils;
        using ast::nodes::expressions::ArrayLiteralNode;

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

        bool isPrimitiveValue(value::ValueType type)
        {
            return type == value::ValueType::INT || type == value::ValueType::FLOAT ||
                   type == value::ValueType::BOOL || type == value::ValueType::STRING;
        }

        bool namesAny(const std::string& typeName, const std::unordered_set<std::string>* names)
        {
            if (!names)
            {
                return false;
            }
            for (const auto& identifier : TypeConversionUtils::typeIdentifiers(typeName))
            {
                if (names->count(identifier))
                {
                    return true;
                }
            }
            return false;
        }

        // "1" for a flat literal; "[1][0]" inside a nested one.
        std::string indexText(const std::vector<size_t>& path)
        {
            if (path.size() == 1)
            {
                return std::to_string(path.front());
            }
            std::string text;
            for (size_t index : path)
            {
                text += "[" + std::to_string(index) + "]";
            }
            return text;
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

    bool ArrayLiteralElementType::mayHoldNull(ArrayLiteralNode* literal) const
    {
        const auto& elements = literal->getElements();
        return std::any_of(elements.begin(), elements.end(), [this](const auto& element) {
            return ctx.typeInference.inferExpressionNullable(element.get());
        });
    }

    std::string ArrayLiteralElementType::choose(ArrayLiteralNode* literal) const
    {
        const std::string targetElement = expectedElementType();
        if (!targetElement.empty() && fitsTarget(targetElement, literal))
        {
            return targetElement;
        }
        const std::string inferred = fromElements(literal) + (mayHoldNull(literal) ? "?" : "");
        // A literal headed for an object-typed array slot (`Int[]`, `Object[]`,
        // `T[]`) may later receive objects through it: never primitive storage.
        if (!targetElement.empty() && !isPrimitiveElement(targetElement) && isPrimitiveElement(inferred))
        {
            return "Object";
        }
        return inferred;
    }

    bool ArrayLiteralElementType::takesTargetType(const std::string& targetArrayType, ArrayLiteralNode* literal) const
    {
        const std::string target = TypeConversionUtils::canonicalTypeName(
            TypeConversionUtils::stripNullable(targetArrayType));
        if (!TypeConversionUtils::hasArraySuffix(target))
        {
            return false;
        }
        return fitsTarget(TypeConversionUtils::stripNullable(TypeConversionUtils::peelArrayDimension(target)),
                          literal);
    }

    std::string ArrayLiteralElementType::expectedElementType() const
    {
        if (!ctx.hasExpectedTypeContext())
        {
            return "";
        }
        const std::string target = TypeConversionUtils::canonicalTypeName(TypeConversionUtils::stripNullable(
            ctx.getCurrentExpectedTypeContext().expectedClassName));
        if (!TypeConversionUtils::hasArraySuffix(target))
        {
            return "";
        }
        return TypeConversionUtils::peelArrayDimension(target);
    }

    bool ArrayLiteralElementType::fitsTarget(const std::string& declaredElement, ArrayLiteralNode* literal) const
    {
        const std::string elementType = TypeConversionUtils::stripNullable(declaredElement);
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
        if (auto* conditional = dynamic_cast<ast::TernaryOpNode*>(element))
        {
            return elementFits(elementType, conditional->getTrueExpression()) &&
                   elementFits(elementType, conditional->getFalseExpression());
        }
        const value::ValueType type = ctx.typeInference.inferExpressionType(element);
        if (type == value::ValueType::VOID)
        {
            return true; // unknown: an object array accepts any value
        }
        if (auto* nested = dynamic_cast<ArrayLiteralNode*>(element))
        {
            return nestedLiteralFits(elementType, nested);
        }
        if (mentionsTypeParamInScope(ctx, elementType) && isPrimitiveValue(type))
        {
            return false; // nothing says that T is a box class
        }
        if (boxedPrimitive(elementType) == type)
        {
            return true; // boxed when it is stored
        }
        const std::string source = staticClassName(element);
        return source.empty() ||
               ctx.typeValidator.classifyObjectAssignment(elementType, source) ==
                   types::TypeValidator::ObjectAssignability::Ok;
    }

    bool ArrayLiteralElementType::isUsable(const std::string& elementType, ArrayLiteralNode* literal) const
    {
        const bool named = mentionsTypeParamInScope(ctx, elementType)
            ? namesTypes(elementType, true) && typeParameterRowsMatch(elementType, literal)
            : isConcrete(elementType);
        return named && genericElementsMatch(elementType, literal);
    }

    bool ArrayLiteralElementType::typeParameterRowsMatch(const std::string& elementType,
                                                         ArrayLiteralNode* literal) const
    {
        if (!TypeConversionUtils::hasArraySuffix(elementType))
        {
            return true;
        }
        const auto& elements = literal->getElements();
        return std::all_of(elements.begin(), elements.end(), [](const auto& element) {
            return isNullLiteral(element.get()) || dynamic_cast<ArrayLiteralNode*>(element.get()) ||
                   dynamic_cast<ast::ArrayCreationNode*>(element.get());
        });
    }

    bool ArrayLiteralElementType::isConcrete(const std::string& typeName) const
    {
        return namesTypes(typeName, false);
    }

    bool ArrayLiteralElementType::namesTypes(const std::string& typeName, bool allowTypeParameters) const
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
                if (!allowTypeParameters)
                {
                    return false;
                }
                continue;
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
            if (!newNode || TypeConversionUtils::canonicalTypeName(newNode->getClassName()) != elementType)
            {
                return false;
            }
        }
        return true;
    }

    std::string ArrayLiteralElementType::staticClassName(ast::ASTNode* element) const
    {
        return TypeConversionUtils::canonicalTypeName(ctx.typeInference.inferExpressionClassName(element));
    }

    std::optional<ArrayLiteralElementType::Mismatch> ArrayLiteralElementType::findMismatch(
        const std::string& targetArrayType, ArrayLiteralNode* literal,
        const std::unordered_set<std::string>* openTypeParameters) const
    {
        const std::string target = TypeConversionUtils::canonicalTypeName(
            TypeConversionUtils::stripNullable(targetArrayType));
        if (!TypeConversionUtils::hasArraySuffix(target))
        {
            return std::nullopt;
        }
        std::vector<size_t> path;
        return mismatchIn(target, literal, openTypeParameters, path);
    }

    std::optional<ArrayLiteralElementType::Mismatch> ArrayLiteralElementType::mismatchIn(
        const std::string& arrayType, ArrayLiteralNode* literal,
        const std::unordered_set<std::string>* openTypeParameters, std::vector<size_t>& path) const
    {
        const std::string elementType =
            TypeConversionUtils::stripNullable(TypeConversionUtils::peelArrayDimension(arrayType));
        // A type parameter proves nothing.
        if ((elementType == "Object" && literal->getTakesPrimitives()) || !isConcrete(elementType) || namesAny(elementType, openTypeParameters))
        {
            return std::nullopt;
        }
        const auto& elements = literal->getElements();
        for (size_t i = 0; i < elements.size(); ++i)
        {
            path.push_back(i);
            auto* nested = dynamic_cast<ArrayLiteralNode*>(elements[i].get());
            if (nested && TypeConversionUtils::hasArraySuffix(elementType))
            {
                // A row: its own elements are checked against the row type.
                if (auto inner = mismatchIn(elementType, nested, openTypeParameters, path))
                {
                    return inner;
                }
            }
            else if (const std::string actual = provenMisfit(elementType, elements[i].get()); !actual.empty())
            {
                return Mismatch{elementType, actual, indexText(path)};
            }
            path.pop_back();
        }
        return std::nullopt;
    }

    std::string ArrayLiteralElementType::provenMisfit(const std::string& elementType, ast::ASTNode* element) const
    {
        if (auto* conditional = dynamic_cast<ast::TernaryOpNode*>(element))
        {
            const std::string misfit = provenMisfit(elementType, conditional->getTrueExpression());
            return misfit.empty() ? provenMisfit(elementType, conditional->getFalseExpression()) : misfit;
        }
        if (isNullLiteral(element))
        {
            return ""; // null in a primitive literal is reported by ArrayCompiler
        }
        const value::ValueType type = ctx.typeInference.inferExpressionType(element);
        std::string actual;
        if (isPrimitiveValue(type))
        {
            actual = TypeConversionUtils::getTypeDisplayName(type);
        }
        else if (type == value::ValueType::OBJECT || type == value::ValueType::ARRAY)
        {
            actual = TypeConversionUtils::stripNullable(staticClassName(element));
        }
        if (actual.empty() || (elementType == "Object" && !isPrimitiveValue(type)))
        {
            return ""; // unknown static type, or any object or array in an Object
        }

        if (isPrimitiveElement(elementType))
        {
            // A box operand is left to the assignment check (it may unbox).
            const value::ValueType target = TypeConversionUtils::stringToValueType(elementType);
            const bool fits = type == target ||
                              (target == value::ValueType::FLOAT && type == value::ValueType::INT) ||
                              (!isPrimitiveValue(type) && boxedPrimitive(actual) != value::ValueType::VOID);
            return fits ? "" : actual;
        }
        if (isPrimitiveValue(type))
        {
            // MYT-734: only its box class takes a primitive (and stores it
            // raw); Object and an interface do not.
            return boxedPrimitive(elementType) == type ? "" : actual;
        }
        if (!isConcrete(actual))
        {
            return ""; // a type parameter or a coarse name ("object")
        }
        return ctx.typeValidator.classifyObjectAssignment(elementType, actual) ==
                       types::TypeValidator::ObjectAssignability::Ok
                   ? ""
                   : actual;
    }
}

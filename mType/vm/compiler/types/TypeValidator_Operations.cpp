#include "TypeValidator.hpp"
#include <cstddef>
#include <optional>
#include <unordered_set>
#include <vector>
#include "BoxOperatorPlan.hpp"
#include "SupertypeProjector.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::compiler::types
{
    namespace stdlib = ::constants::stdlib;

    bool TypeValidator::isArithmeticOperationValid(value::ValueType leftType, value::ValueType rightType, token::TokenType op) const
    {
        // String concatenation with +
        if (op == token::TokenType::PLUS &&
            (leftType == value::ValueType::STRING || rightType == value::ValueType::STRING)) {
            return true;
        }

        // Numeric operations: both must be int or float
        if ((leftType == value::ValueType::INT || leftType == value::ValueType::FLOAT) &&
            (rightType == value::ValueType::INT || rightType == value::ValueType::FLOAT)) {
            return true;
        }

        // Allow operations on wrapper object types (Int, Float, String, Bool)
        // These will be translated to method calls (add, subtract, multiply, divide, etc.)
        if (leftType == value::ValueType::OBJECT && rightType == value::ValueType::OBJECT) {
            return true;
        }

        // Allow mixed primitive and object types (auto-boxing/unboxing)
        if ((leftType == value::ValueType::OBJECT &&
             (rightType == value::ValueType::INT || rightType == value::ValueType::FLOAT ||
              rightType == value::ValueType::STRING || rightType == value::ValueType::BOOL)) ||
            (rightType == value::ValueType::OBJECT &&
             (leftType == value::ValueType::INT || leftType == value::ValueType::FLOAT ||
              leftType == value::ValueType::STRING || leftType == value::ValueType::BOOL))) {
            return true;
        }

        return false;
    }

    bool TypeValidator::isComparisonOperationValid(value::ValueType leftType, value::ValueType rightType, token::TokenType op,
                                                   bool leftIsNull, bool rightIsNull) const
    {
        // For == and !=, allow comparing any type with null
        if (op == token::TokenType::EQUALS || op == token::TokenType::NOT_EQUALS) {
            if (leftIsNull || rightIsNull) {
                return true;
            }
            if (leftType == rightType) {
                return true;
            }
            // Allow comparing numeric types
            if ((leftType == value::ValueType::INT || leftType == value::ValueType::FLOAT) &&
                (rightType == value::ValueType::INT || rightType == value::ValueType::FLOAT)) {
                return true;
            }
        } else {
            // For <, >, <=, >=: only same types or numeric types
            if (leftType == rightType) {
                return true;
            }
            if ((leftType == value::ValueType::INT || leftType == value::ValueType::FLOAT) &&
                (rightType == value::ValueType::INT || rightType == value::ValueType::FLOAT)) {
                return true;
            }
        }

        return false;
    }

    bool TypeValidator::isComparisonOperationValid(
        value::ValueType leftType,
        const std::string& leftClassName,
        value::ValueType rightType,
        const std::string& rightClassName,
        token::TokenType op,
        bool leftIsNull,
        bool rightIsNull
    ) const
    {
        // For == and !=, allow comparing any type with null
        if (op == token::TokenType::EQUALS || op == token::TokenType::NOT_EQUALS) {
            if (leftIsNull || rightIsNull) {
                return true;
            }

            // Allow comparing numeric primitives
            if ((leftType == value::ValueType::INT || leftType == value::ValueType::FLOAT) &&
                (rightType == value::ValueType::INT || rightType == value::ValueType::FLOAT)) {
                return true;
            }

            // For objects, check class names
            if (leftType == value::ValueType::OBJECT && rightType == value::ValueType::OBJECT) {
                // Disallow comparing unrelated object types, but allow boxed primitives
                // (Int, Float, Bool, String) for auto-boxing.
                static const std::unordered_set<std::string> boxedPrimitives = {"Int", "Float", "Bool", "String"};

                bool leftIsBoxed = boxedPrimitives.find(leftClassName) != boxedPrimitives.end();
                bool rightIsBoxed = boxedPrimitives.find(rightClassName) != boxedPrimitives.end();

                if (leftClassName == rightClassName) {
                    return true;
                }
                if (leftIsBoxed && rightIsBoxed) {
                    return true;
                }

                // MYT-612: related references (Java's rule).
                return referencesComparable(leftClassName, rightClassName);
            }

            // For same primitive types
            if (leftType == rightType && leftType != value::ValueType::OBJECT) {
                return true;
            }

        } else {
            // For <, >, <=, >=: only same types or numeric types
            if ((leftType == value::ValueType::INT || leftType == value::ValueType::FLOAT) &&
                (rightType == value::ValueType::INT || rightType == value::ValueType::FLOAT)) {
                return true;
            }

            // For objects, only allow if same class
            if (leftType == value::ValueType::OBJECT && rightType == value::ValueType::OBJECT) {
                return leftClassName == rightClassName;
            }

            // For same primitive types
            if (leftType == rightType && leftType != value::ValueType::OBJECT) {
                return true;
            }
        }

        return false;
    }

    bool TypeValidator::isEqualityComparable(value::ValueType leftType, const std::string& leftClassName,
                                             value::ValueType rightType, const std::string& rightClassName) const
    {
        const auto comparesWithAnything = [](value::ValueType type) {
            return type == value::ValueType::VOID || type == value::ValueType::NULL_TYPE;
        };
        return comparesWithAnything(leftType) || comparesWithAnything(rightType) ||
               isComparisonOperationValid(leftType, leftClassName, rightType, rightClassName,
                                          token::TokenType::EQUALS, /*leftIsNull*/ false, /*rightIsNull*/ false);
    }

    bool TypeValidator::isLogicalOperationValid(value::ValueType leftType, value::ValueType rightType) const
    {
        // PHASE 4: Allow Bool objects (which will be auto-unboxed) or primitive bools.
        // Logical operations work with: bool && bool, Bool && Bool, bool && Bool, Bool && bool
        if ((leftType == value::ValueType::BOOL || leftType == value::ValueType::OBJECT) &&
            (rightType == value::ValueType::BOOL || rightType == value::ValueType::OBJECT)) {
            return true;
        }
        return false;
    }

    bool TypeValidator::isBitwiseOperationValid(value::ValueType leftType, value::ValueType rightType) const
    {
        return leftType == value::ValueType::INT && rightType == value::ValueType::INT;
    }

    void TypeValidator::throwBinaryOperationError(value::ValueType leftType, value::ValueType rightType, token::TokenType op,
                                                  const ast::SourceLocation& location) const
    {
        throwBinaryOperationError(::types::TypeConversionUtils::getTypeDisplayName(leftType),
                                  ::types::TypeConversionUtils::getTypeDisplayName(rightType), op, location);
    }

    std::string TypeValidator::binaryOperatorText(token::TokenType op)
    {
        switch (op) {
            case token::TokenType::PLUS: return "+";
            case token::TokenType::MINUS: return "-";
            case token::TokenType::MULTIPLY: return "*";
            case token::TokenType::DIVIDE: return "/";
            case token::TokenType::MODULO: return "%";
            case token::TokenType::AND: return "&&";
            case token::TokenType::OR: return "||";
            case token::TokenType::BITWISE_AND: return "&";
            case token::TokenType::BITWISE_OR: return "|";
            case token::TokenType::BITWISE_XOR: return "^";
            case token::TokenType::LEFT_SHIFT: return "<<";
            case token::TokenType::RIGHT_SHIFT: return ">>";
            // MYT-611: comparisons used to print as 'operator'.
            case token::TokenType::LESS: return "<";
            case token::TokenType::GREATER: return ">";
            case token::TokenType::LESS_EQUALS: return "<=";
            case token::TokenType::GREATER_EQUALS: return ">=";
            case token::TokenType::EQUALS: return "==";
            case token::TokenType::NOT_EQUALS: return "!=";
            default: return "operator";
        }
    }

    void TypeValidator::throwBinaryOperationError(const std::string& leftTypeStr, const std::string& rightTypeStr,
                                                  token::TokenType op, const ast::SourceLocation& location) const
    {
        throw errors::TypeException(
            "Invalid operation: cannot apply '" + binaryOperatorText(op) + "' to " + leftTypeStr + " and " + rightTypeStr,
            location
        );
    }

    void TypeValidator::validateBinaryOperation(
        value::ValueType leftType,
        value::ValueType rightType,
        token::TokenType op,
        bool leftIsNull,
        bool rightIsNull,
        const ast::SourceLocation& location
    ) const
    {
        if (leftType == value::ValueType::VOID || rightType == value::ValueType::VOID) {
            return;
        }

        bool isValid = false;

        if (op == token::TokenType::PLUS || op == token::TokenType::MINUS ||
            op == token::TokenType::MULTIPLY || op == token::TokenType::DIVIDE ||
            op == token::TokenType::MODULO) {
            isValid = isArithmeticOperationValid(leftType, rightType, op);
        }
        else if (op == token::TokenType::EQUALS || op == token::TokenType::NOT_EQUALS ||
                 op == token::TokenType::LESS || op == token::TokenType::GREATER ||
                 op == token::TokenType::LESS_EQUALS || op == token::TokenType::GREATER_EQUALS) {
            isValid = isComparisonOperationValid(leftType, rightType, op, leftIsNull, rightIsNull);
        }
        else if (op == token::TokenType::AND || op == token::TokenType::OR) {
            isValid = isLogicalOperationValid(leftType, rightType);
        }
        else if (op == token::TokenType::BITWISE_AND || op == token::TokenType::BITWISE_OR ||
                 op == token::TokenType::BITWISE_XOR || op == token::TokenType::LEFT_SHIFT ||
                 op == token::TokenType::RIGHT_SHIFT) {
            isValid = isBitwiseOperationValid(leftType, rightType);
        }
        else {
            isValid = true;
        }

        if (!isValid) {
            throwBinaryOperationError(leftType, rightType, op, location);
        }
    }

    void TypeValidator::validateBinaryOperation(
        value::ValueType leftType,
        const std::string& leftClassName,
        value::ValueType rightType,
        const std::string& rightClassName,
        token::TokenType op,
        bool leftIsNull,
        bool rightIsNull,
        const ast::SourceLocation& location
    ) const
    {
        if (leftType == value::ValueType::VOID || rightType == value::ValueType::VOID) {
            return;
        }

        bool isValid = false;

        if (op == token::TokenType::PLUS || op == token::TokenType::MINUS ||
            op == token::TokenType::MULTIPLY || op == token::TokenType::DIVIDE ||
            op == token::TokenType::MODULO) {
            const auto left = BoxOperatorPlan::checkedOperand(leftType, leftClassName, rightType, rightClassName, op);
            rightType = BoxOperatorPlan::checkedOperand(rightType, rightClassName, leftType, leftClassName, op);
            leftType = left;
            isValid = isArithmeticOperationValid(leftType, rightType, op);
        }
        else if (op == token::TokenType::EQUALS || op == token::TokenType::NOT_EQUALS ||
                 op == token::TokenType::LESS || op == token::TokenType::GREATER ||
                 op == token::TokenType::LESS_EQUALS || op == token::TokenType::GREATER_EQUALS) {
            isValid = isComparisonOperationValid(leftType, leftClassName, rightType, rightClassName, op, leftIsNull, rightIsNull);
        }
        else if (op == token::TokenType::AND || op == token::TokenType::OR) {
            isValid = isLogicalOperationValid(leftType, rightType);
        }
        else if (op == token::TokenType::BITWISE_AND || op == token::TokenType::BITWISE_OR ||
                 op == token::TokenType::BITWISE_XOR || op == token::TokenType::LEFT_SHIFT ||
                 op == token::TokenType::RIGHT_SHIFT) {
            isValid = isBitwiseOperationValid(leftType, rightType);
        }
        else {
            isValid = true;
        }

        if (!isValid) {
            // MYT-612: two references are reported by class ("Dog and Cat"),
            // not as "object and object".
            if (leftType == value::ValueType::OBJECT && rightType == value::ValueType::OBJECT &&
                !leftClassName.empty() && !rightClassName.empty()) {
                throwBinaryOperationError(leftClassName, rightClassName, op, location);
            }
            throwBinaryOperationError(leftType, rightType, op, location);
        }
    }

    std::string TypeValidator::findIterableInInterfaceHierarchy(
        const std::string& interfaceName,
        std::unordered_set<std::string>& visited
    ) const
    {
        std::string baseInterfaceName = stripGenericParameters(interfaceName);
        if (visited.count(baseInterfaceName)) {
            return "";
        }
        visited.insert(baseInterfaceName);

        if (baseInterfaceName == stdlib::iterable::NAME) {
            // "FOUND" marker — caller extracts element type from the collection class.
            return "FOUND";
        }

        auto interfaceDef = environment->findInterface(baseInterfaceName);
        if (interfaceDef) {
            const auto& extendedInterfaces = interfaceDef->getExtendedInterfaces();
            for (const auto& extendedInterface : extendedInterfaces) {
                std::string result = findIterableInInterfaceHierarchy(extendedInterface, visited);
                if (!result.empty()) {
                    return result;
                }
            }
        }

        return "";
    }

    namespace
    {
        // The first type argument of a type name, or "Object" when it has
        // none: ArrayList<String> -> String, HashMap<K,V> -> K. Only for a
        // source that cannot be viewed as Iterable<X> (a raw type).
        std::string firstTypeArgumentOrObject(const std::string& className)
        {
            size_t openBracket = className.find('<');
            size_t closeBracket = className.rfind('>');
            if (openBracket == std::string::npos || closeBracket == std::string::npos ||
                closeBracket <= openBracket) {
                return "Object";
            }

            std::string genericParams = className.substr(openBracket + 1, closeBracket - openBracket - 1);
            size_t commaPos = genericParams.find(',');
            if (commaPos == std::string::npos) {
                return genericParams;
            }

            std::string elementType = genericParams.substr(0, commaPos);
            size_t firstNonSpace = elementType.find_first_not_of(" \t");
            size_t lastNonSpace = elementType.find_last_not_of(" \t");
            if (firstNonSpace != std::string::npos && lastNonSpace != std::string::npos) {
                elementType = elementType.substr(firstNonSpace, lastNonSpace - firstNonSpace + 1);
            }
            return elementType;
        }
    }

    std::optional<std::string> TypeValidator::projectedIterableElement(const std::string& sourceType) const
    {
        auto projected = SupertypeProjector(*environment).project(sourceType, stdlib::iterable::NAME);
        if (!projected) {
            return std::nullopt;
        }
        const auto arguments = ::types::TypeSubstitutionService().extractTypeArguments(*projected);
        return arguments.empty() ? std::string("Object") : arguments.front();
    }

    void TypeValidator::requireIterableByName(
        const std::string& sourceType,
        const std::string& className,
        const ast::SourceLocation& location
    ) const
    {
        const std::string baseName = stripGenericParameters(sourceType);
        auto classDef = environment->findClass(baseName);
        // MYT-614: an interface is a for-each source too (List<Int> xs).
        const bool isInterface = !classDef && environment->findInterface(baseName) != nullptr;
        if (!classDef && !isInterface) {
            throw errors::TypeException(
                "Type error: Cannot use for-each loop on type '" + className +
                "' - class definition not found",
                location
            );
        }

        // A class: its own interfaces, then its parent's. An interface: itself.
        std::vector<std::string> candidates;
        if (isInterface) {
            candidates.push_back(baseName);
        } else {
            candidates = classDef->getImplementedInterfaces();
            // MYT-498: a generic parent ("Bag<Tag>") is registered as Bag.
            const std::string parentClassName =
                ::types::TypeConversionUtils::extractBaseTypeName(classDef->getParentClassName());
            auto parentClass = parentClassName.empty() ? nullptr : environment->findClass(parentClassName);
            if (parentClass) {
                const auto& parentInterfaces = parentClass->getImplementedInterfaces();
                candidates.insert(candidates.end(), parentInterfaces.begin(), parentInterfaces.end());
            }
        }

        for (const auto& interfaceName : candidates) {
            std::unordered_set<std::string> visited;
            if (!findIterableInInterfaceHierarchy(interfaceName, visited).empty()) {
                return;
            }
        }
        throw errors::TypeException(
            "Type error: Cannot use for-each loop on type '" + className +
            "' - it does not implement Iterable<T> interface",
            location
        );
    }

    void TypeValidator::requireLoopVariableAccepts(
        const std::string& loopVarType,
        const std::string& elementType,
        const std::string& className,
        const ast::SourceLocation& location
    ) const
    {
        std::string strippedLoopVarType = stripGenericParameters(loopVarType);
        std::string strippedElementType = stripGenericParameters(elementType);

        // An `Object` loop variable takes any element: every element of an
        // Iterable is an object.
        if (strippedLoopVarType == strippedElementType || strippedLoopVarType == "Object") {
            return;
        }
        if (!isClassCompatible(strippedElementType, strippedLoopVarType)) {
            throw errors::TypeException(
                "Type error: For-each loop variable type '" + loopVarType +
                "' is incompatible with iterator element type '" + elementType +
                "'. Collection '" + className + "' is Iterable<" + elementType + ">",
                location
            );
        }
    }

    // The source of a for-each must be an Iterable<X>, and the loop variable
    // must accept X.
    //
    // MYT-614: X is the argument of the source's Iterable supertype, found
    // through `extends` / `implements` with type arguments substituted. The
    // source used to have to be a class (`List<Int> xs` was "class definition
    // not found"), and X was the first type argument of its static type, so a
    // non-generic `Roster implements Iterable<Player>` iterated as Object and
    // a `MyList extends ArrayList<Int>` was not iterable at all.
    std::string TypeValidator::validateAndExtractIterableElementType(
        const std::string& className,
        const std::string& loopVarType,
        const ast::SourceLocation& location
    ) const
    {
        const std::string sourceType = ::types::TypeConversionUtils::stripNullable(className);

        std::string elementType;
        if (auto projected = projectedIterableElement(sourceType)) {
            // MYT-499: the element of an `Iterable<Apple?>` is typed Apple.
            // Whether it may be null is foreachSource::requireNonNullElement's.
            elementType = ::types::TypeConversionUtils::stripNullable(*projected);
        } else {
            // A raw generic type (`ArrayList` without arguments) has no
            // projection; it keeps the by-name rules.
            requireIterableByName(sourceType, className, location);
            elementType = firstTypeArgumentOrObject(sourceType);
        }

        requireLoopVariableAccepts(loopVarType, elementType, className, location);
        return elementType;
    }
}

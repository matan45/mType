#pragma once
#include "../../../environment/Environment.hpp"
#include "../../../value/ValueType.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../../../token/TokenType.hpp"
#include <functional>
#include <string>
#include <memory>
#include <unordered_set>

namespace vm::compiler::types
{
    /**
     * Validates type compatibility and conversions
     * Checks class inheritance, interface implementation, and type assignments
     */
    class TypeValidator
    {
    public:
        explicit TypeValidator(std::shared_ptr<environment::Environment> environment);
        ~TypeValidator() = default;

        // Class compatibility checking
        bool isClassCompatible(const std::string& derivedClass, const std::string& baseClass) const;

        // Type assignment validation
        void validateAssignment(
            value::ValueType varType,
            const std::string& varClassName,
            value::ValueType valueType,
            const std::string& valueClassName,
            bool isNullValue,
            const ast::SourceLocation& location,
            bool isNullableTarget = true
        ) const;

        // MYT-600: one assignability rule for object and array class names,
        // shared by declarations, reassignment, returns, element stores, field
        // stores and argument passing.
        enum class ObjectAssignability
        {
            Ok,
            BaseMismatch,            // unrelated classes / interfaces
            TypeArgumentMismatch,    // Bx<Apple> vs Bx<Pear>: generic arguments are invariant
            ArrayDimensionMismatch,  // Num[] vs Num[][]
            ArrayElementMismatch     // Animal[] vs Dog[]: arrays are invariant (MYT-137)
        };

        // Can a value of class `source` be stored where `target` is declared?
        // Generic arguments are compared after viewing `source` as `target`'s
        // class (SupertypeProjector). An argument that is not concrete (an
        // unbound type parameter, an unknown name) never causes a mismatch;
        // `calleeTypeParameters` adds the callee's own parameter names, which
        // can survive substitution at a call site.
        ObjectAssignability classifyObjectAssignment(
            const std::string& target,
            const std::string& source,
            const std::unordered_set<std::string>* calleeTypeParameters = nullptr
        ) const;

        // Names the type parameters in scope at the current compile point
        // (class, method, function). Set by BytecodeCompiler.
        void setTypeParameterOracle(std::function<bool(const std::string&)> oracle);

        // Binary operation validation
        void validateBinaryOperation(
            value::ValueType leftType,
            value::ValueType rightType,
            token::TokenType op,
            bool leftIsNull,
            bool rightIsNull,
            const ast::SourceLocation& location
        ) const;

        // Binary operation validation with class names (for object comparison checking)
        void validateBinaryOperation(
            value::ValueType leftType,
            const std::string& leftClassName,
            value::ValueType rightType,
            const std::string& rightClassName,
            token::TokenType op,
            bool leftIsNull,
            bool rightIsNull,
            const ast::SourceLocation& location
        ) const;

        // Iterator type validation
        std::string validateAndExtractIterableElementType(
            const std::string& className,
            const std::string& loopVarType,
            const ast::SourceLocation& location
        ) const;

    private:
        std::shared_ptr<environment::Environment> environment;
        std::function<bool(const std::string&)> typeParameterOracle;

        // MYT-600 (TypeValidator_Generics.cpp)
        bool typeArgumentsConflict(
            const std::string& target,
            const std::string& source,
            const std::unordered_set<std::string>* calleeTypeParameters) const;
        bool isConcreteTypeArgument(
            const std::string& typeArgument,
            const std::unordered_set<std::string>* calleeTypeParameters) const;
        ObjectAssignability classifyArrayAssignment(
            const std::string& target,
            const std::string& source,
            const std::unordered_set<std::string>* calleeTypeParameters) const;

        // MYT-612 (TypeValidator_Generics.cpp): may a reference of type
        // `left` and one of type `right` point at the same object (Java's
        // rule for `==` between references)?
        bool referencesComparable(const std::string& left, const std::string& right) const;
        bool isTypeParameterName(const std::string& name) const;
        bool interfaceMeetsOpenType(const std::string& interfaceName, const std::string& other) const;

        // Helper methods
        bool checkInterfaceHierarchy(
            const std::string& interfaceName,
            const std::string& targetInterface,
            std::unordered_set<std::string>& visited
        ) const;

        std::string stripGenericParameters(const std::string& typeName) const;

        // Helper for finding Iterable in interface hierarchy
        std::string findIterableInInterfaceHierarchy(
            const std::string& interfaceName,
            std::unordered_set<std::string>& visited
        ) const;

        // Helper methods for validateAssignment
        std::string normalizeArrayType(const std::string& type) const;
        bool validatePromiseTypeAssignment(const std::string& varClassName, const std::string& valueClassName) const;
        void validateObjectTypeAssignment(const std::string& varClassName, const std::string& valueClassName,
                                          const ast::SourceLocation& location) const;
        void validatePrimitiveToObjectAssignment(value::ValueType varType, const std::string& varClassName,
                                                 value::ValueType valueType, const ast::SourceLocation& location) const;
        void validatePrimitiveTypeAssignment(value::ValueType varType, value::ValueType valueType,
                                             const ast::SourceLocation& location) const;

        // Helper methods for validateBinaryOperation
        bool isArithmeticOperationValid(value::ValueType leftType, value::ValueType rightType, token::TokenType op) const;
        bool isComparisonOperationValid(value::ValueType leftType, value::ValueType rightType, token::TokenType op,
                                       bool leftIsNull, bool rightIsNull) const;
        bool isComparisonOperationValid(value::ValueType leftType, const std::string& leftClassName,
                                       value::ValueType rightType, const std::string& rightClassName,
                                       token::TokenType op, bool leftIsNull, bool rightIsNull) const;
        bool isLogicalOperationValid(value::ValueType leftType, value::ValueType rightType) const;
        bool isBitwiseOperationValid(value::ValueType leftType, value::ValueType rightType) const;
        void throwBinaryOperationError(const std::string& leftText, const std::string& rightText, token::TokenType op,
                                       const ast::SourceLocation& location) const;
        void throwBinaryOperationError(value::ValueType leftType, value::ValueType rightType, token::TokenType op,
                                       const ast::SourceLocation& location) const;
    };
}

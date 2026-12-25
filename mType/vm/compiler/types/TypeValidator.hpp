#pragma once
#include "../../../environment/Environment.hpp"
#include "../../../value/ValueType.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../../../token/TokenType.hpp"
#include <functional>
#include <optional>
#include <string>
#include <memory>
#include <unordered_set>
#include <vector>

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
        // class (SupertypeProjector). A type parameter in scope is a type of its
        // own. An argument that is not concrete never causes a mismatch: an
        // unknown name, or one of `calleeTypeParameters`, those a call leaves
        // open.
        ObjectAssignability classifyObjectAssignment(
            const std::string& target,
            const std::string& source,
            const std::unordered_set<std::string>* calleeTypeParameters = nullptr
        ) const;

        // Names the type parameters in scope at the current compile point
        // (class, method, function). Set by BytecodeCompiler.
        void setTypeParameterOracle(std::function<bool(const std::string&)> oracle);
        // The bounds of a type parameter in scope ("Named" for `T extends
        // Named`). Set by BytecodeCompiler.
        void setTypeParameterBounds(std::function<std::vector<std::string>(const std::string&)> bounds);
        // The function, method or class that declares a type parameter in scope,
        // for messages. Set by BytecodeCompiler.
        void setTypeParameterOwner(std::function<std::string(const std::string&)> owner);
        bool isTypeParameterInScope(const std::string& name) const;
        std::vector<std::string> boundsOfTypeParameter(const std::string& name) const;
        // The end of a message that refuses a `source` for a `target`: what the
        // type parameter in scope that sets them apart stands for (" (T is a
        // type parameter of 'wrap' and may be any type)"), else "".
        std::string typeParameterNote(const std::string& target, const std::string& source) const;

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

        // The operator as written ("+"), for messages.
        static std::string binaryOperatorText(token::TokenType op);

        // Whether `left == right` compiles for operands of these types (a type
        // that is not known, and null, compare with anything).
        bool isEqualityComparable(value::ValueType leftType, const std::string& leftClassName,
                                  value::ValueType rightType, const std::string& rightClassName) const;

        // Iterator type validation
        std::string validateAndExtractIterableElementType(
            const std::string& className,
            const std::string& loopVarType,
            const ast::SourceLocation& location
        ) const;

        // MYT-614 (for-each source validation, TypeValidator_Operations.cpp).
        // The X of the Iterable<X> that `sourceType` is, through `extends` and
        // `implements` with type arguments substituted: Int for List<Int>,
        // K for Map<K,V>, Player for a `Roster implements Iterable<Player>`.
        // nullopt when the source is not an Iterable or is used raw.
        // Public since MYT-620: the for-each compiler asks it of a type
        // parameter's bounds.
        std::optional<std::string> projectedIterableElement(const std::string& sourceType) const;

    private:
        std::shared_ptr<environment::Environment> environment;
        std::function<bool(const std::string&)> typeParameterOracle;
        std::function<std::vector<std::string>(const std::string&)> typeParameterBounds;
        std::function<std::string(const std::string&)> typeParameterOwner;

        // MYT-600 (TypeValidator_Generics.cpp)
        bool typeArgumentsConflict(
            const std::string& target,
            const std::string& source,
            const std::unordered_set<std::string>* calleeTypeParameters) const;
        bool isConcreteTypeArgument(
            const std::string& typeArgument,
            const std::unordered_set<std::string>* calleeTypeParameters) const;
        // A value typed by the type parameter `source` is an Object and
        // everything the parameter's bounds are.
        bool typeParameterWidensTo(const std::string& target, const std::string& source,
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

        // The by-name check used when no projection exists; throws unless the
        // class or interface `sourceType` names reaches Iterable.
        void requireIterableByName(const std::string& sourceType, const std::string& className,
                                   const ast::SourceLocation& location) const;
        void requireLoopVariableAccepts(const std::string& loopVarType, const std::string& elementType,
                                        const std::string& className, const ast::SourceLocation& location) const;

        // Helper methods for validateAssignment
        std::string normalizeArrayType(const std::string& type) const;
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

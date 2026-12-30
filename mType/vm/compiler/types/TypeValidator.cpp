#include "TypeValidator.hpp"
#include "TypeParameterSpelling.hpp"
#include <algorithm>
#include <cstddef>
#include "NullableSpelling.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"
#include <vector>

namespace vm::compiler::types
{
    TypeValidator::TypeValidator(std::shared_ptr<environment::Environment> environment)
        : environment(environment)
    {
    }

    std::string TypeValidator::stripGenericParameters(const std::string& typeName) const
    {
        size_t genericStart = typeName.find('<');
        return (genericStart != std::string::npos) ? typeName.substr(0, genericStart) : typeName;
    }

    bool TypeValidator::checkInterfaceHierarchy(
        const std::string& interfaceName,
        const std::string& targetInterface,
        std::unordered_set<std::string>& visited
    ) const
    {
        if (visited.count(interfaceName)) {
            return false;
        }
        visited.insert(interfaceName);

        std::string interfaceBaseName = stripGenericParameters(interfaceName);
        std::string targetBaseName = stripGenericParameters(targetInterface);

        if (interfaceBaseName == targetBaseName) {
            return true;
        }

        auto interfaceDef = environment->findInterface(interfaceName);
        if (interfaceDef) {
            const auto& extendedInterfaces = interfaceDef->getExtendedInterfaces();
            for (const auto& extendedInterface : extendedInterfaces) {
                if (checkInterfaceHierarchy(extendedInterface, targetInterface, visited)) {
                    return true;
                }
            }
        }

        return false;
    }

    bool TypeValidator::isClassCompatible(const std::string& derivedClass, const std::string& baseClass) const
    {
        if (derivedClass == baseClass) {
            return true;
        }

        // Strip generic type parameters: "InMemoryRepository<User>" -> "InMemoryRepository"
        std::string derivedBaseName = derivedClass;
        size_t derivedGenericStart = derivedClass.find('<');
        if (derivedGenericStart != std::string::npos) {
            derivedBaseName = derivedClass.substr(0, derivedGenericStart);
        }

        std::string baseBaseName = baseClass;
        size_t baseGenericStart = baseClass.find('<');
        if (baseGenericStart != std::string::npos) {
            baseBaseName = baseClass.substr(0, baseGenericStart);
        }

        if (derivedBaseName == baseBaseName) {
            return true;
        }

        // MYT-724: a promise is an Object (it has no class to walk up from).
        if (baseBaseName == "Object" && ::types::BuiltinPromise::isNamedBy(derivedBaseName, environment.get())) {
            return true;
        }

        auto classDef = environment->findClass(derivedBaseName);
        if (classDef) {
            // Walk parent chain, checking implemented interfaces at each level.
            auto currentClass = classDef;
            std::unordered_set<std::string> seen;
            while (currentClass && seen.insert(currentClass->getName()).second) {
                const auto& interfaces = currentClass->getImplementedInterfaces();
                for (const auto& interfaceName : interfaces) {
                    std::string interfaceBaseName = interfaceName;
                    size_t interfaceGenericStart = interfaceName.find('<');
                    if (interfaceGenericStart != std::string::npos) {
                        interfaceBaseName = interfaceName.substr(0, interfaceGenericStart);
                    }

                    std::unordered_set<std::string> visited;
                    if (checkInterfaceHierarchy(interfaceBaseName, baseBaseName, visited)) {
                        return true;
                    }
                }

                auto parentClass = currentClass->getParentClass();
                if (!parentClass && currentClass->hasParentClass()) {
                    // The language server registers classes without linking them.
                    parentClass = environment->findClass(
                        ::types::TypeConversionUtils::extractBaseTypeName(currentClass->getParentClassName()));
                }
                if (parentClass) {
                    std::string parentName = parentClass->getName();
                    std::string parentBaseName = parentName;
                    size_t parentGenericStart = parentName.find('<');
                    if (parentGenericStart != std::string::npos) {
                        parentBaseName = parentName.substr(0, parentGenericStart);
                    }

                    if (parentBaseName == baseBaseName) {
                        return true;
                    }
                }
                currentClass = parentClass;
            }

            return false;
        }

        // derivedClass may be an interface that extends baseClass
        auto interfaceDef = environment->findInterface(derivedBaseName);
        if (interfaceDef) {
            // A value of an interface type is an object reference, so it widens
            // to Object as a class value does through its parent chain
            // (MYT-573: `xs.equals(ys)` with ys typed List<T>, against
            // equals(Object), was rejected).
            if (baseBaseName == "Object") {
                return true;
            }
            std::unordered_set<std::string> visited;
            if (checkInterfaceHierarchy(derivedBaseName, baseBaseName, visited)) {
                return true;
            }
        }

        return false;
    }

    std::string TypeValidator::normalizeArrayType(const std::string& type) const
    {
        std::string normalized = type;
        size_t arrayDepth = 0;

        while (normalized.length() >= 2 && normalized.substr(normalized.length() - 2) == "[]") {
            arrayDepth++;
            normalized = normalized.substr(0, normalized.length() - 2);
        }

        for (size_t i = 0; i < arrayDepth; ++i) {
            normalized = "Array<" + normalized + ">";
        }

        return normalized;
    }

    void TypeValidator::validateObjectTypeAssignment(const std::string& varClassName, const std::string& valueClassName,
                                                     const ast::SourceLocation& location) const
    {
        switch (classifyObjectAssignment(varClassName, valueClassName))
        {
        case ObjectAssignability::Ok:
            return;
        case ObjectAssignability::ArrayDimensionMismatch:
            throw errors::TypeException(
                "Array dimension mismatch: cannot assign " +
                ::types::TypeConversionUtils::stripNullable(valueClassName) + " to " +
                ::types::TypeConversionUtils::stripNullable(varClassName),
                location
            );
        case ObjectAssignability::ArrayElementMismatch:
            // MYT-137: strict declaration-time array invariance. `Animal[] a =
            // new Dog[1]` and `Animal[] a = dogs` are both rejected: once the
            // alias exists the runtime can no longer tell that the storage is
            // Dog-typed. Array literals like `Shape[] s = [new A(), new B()]`
            // stay valid: they are retyped to the declared array type first
            // (retypeArrayLiteralForTarget, MYT-137 target-type-guided inference).
            if (NullableSpelling::addsNullElements(varClassName, valueClassName))
            {
                throw errors::TypeException("Cannot assign '" +
                                                ::types::TypeConversionUtils::stripNullable(valueClassName) + "' to '" +
                                                ::types::TypeConversionUtils::stripNullable(varClassName) +
                                                "': its elements may be null.",
                                            location);
            }
            throw errors::TypeException(
                "Array covariance violation: cannot assign " +
                ::types::TypeConversionUtils::arrayElementTypeName(valueClassName) + "[] to " +
                ::types::TypeConversionUtils::arrayElementTypeName(varClassName) +
                "[] (array element types are invariant; covariance must be "
                "explicit via array literal or runtime cast)" + typeParameterNote(varClassName, valueClassName),
                location
            );
        case ObjectAssignability::BaseMismatch:
        case ObjectAssignability::TypeArgumentMismatch:
            break;
        }
        throw errors::TypeException(
            "Type mismatch: cannot assign " + valueClassName + " to " + varClassName +
                typeParameterNote(varClassName, valueClassName),
            location
        );
    }

    void TypeValidator::validatePrimitiveToObjectAssignment(value::ValueType varType, const std::string& varClassName,
                                                            value::ValueType valueType, const ast::SourceLocation& location) const
    {
        if (varType != value::ValueType::OBJECT || valueType == value::ValueType::OBJECT || valueType == value::ValueType::VOID) {
            return;
        }

        // PHASE 4: primitive-to-Box auto-boxing.
        if ((varClassName == "Int" && valueType == value::ValueType::INT) ||
            (varClassName == "Float" && valueType == value::ValueType::FLOAT) ||
            (varClassName == "Bool" && valueType == value::ValueType::BOOL) ||
            (varClassName == "String" && valueType == value::ValueType::STRING)) {
            return;
        }

        // MYT-281: arrays widen to `Object` (the universal heap-typed slot).
        // The runtime preserves the array bridge through Object-typed
        // variables, fields, and parameters; round-trip narrowing goes
        // through `(T[])obj` which validates element type at the cast.
        if (varClassName == "Object" && valueType == value::ValueType::ARRAY) {
            return;
        }

        // Unresolved generic object slots (T, V, Box<T>, etc.) are validated
        // when concrete bindings are available. Do not reject primitive values
        // here based only on the placeholder name. MYT-734: a declared class or
        // interface named with one letter is no placeholder.
        // One of the code being compiled is known: it takes no primitive.
        const auto names = ::types::TypeConversionUtils::typeIdentifiers(varClassName);
        const bool isOpen = std::any_of(names.begin(), names.end(), [this](const std::string& name) {
            return !isTypeParameterInScope(name) && TypeParameterSpelling::matches(*environment, name);
        });
        if (isOpen) {
            return;
        }

        if (!varClassName.empty()) {
            std::string valueTypeStr = ::types::TypeConversionUtils::getTypeDisplayName(valueType);
            throw errors::TypeException(
                "Type mismatch: cannot assign primitive " + valueTypeStr + " to object type " + varClassName +
                    typeParameterNote(varClassName, valueTypeStr),
                location
            );
        }
    }

    void TypeValidator::validatePrimitiveTypeAssignment(value::ValueType varType, value::ValueType valueType,
                                                        const ast::SourceLocation& location) const
    {
        if (varType == value::ValueType::OBJECT || valueType == value::ValueType::VOID || valueType == varType) {
            return;
        }

        // INT widens to FLOAT.
        if (valueType == value::ValueType::INT && varType == value::ValueType::FLOAT) {
            return;
        }

        std::string varTypeStr = ::types::TypeConversionUtils::getTypeDisplayName(varType);
        std::string valueTypeStr = ::types::TypeConversionUtils::getTypeDisplayName(valueType);
        throw errors::TypeException(
            "Type mismatch: cannot assign " + valueTypeStr + " to " + varTypeStr,
            location
        );
    }

    void TypeValidator::validateAssignment(
        value::ValueType varType,
        const std::string& varClassName,
        value::ValueType valueType,
        const std::string& valueClassName,
        bool isNullValue,
        const ast::SourceLocation& location,
        bool isNullableTarget
    ) const
    {
        if (isNullValue && varType == value::ValueType::OBJECT) {
            if (isNullableTarget) {
                return;
            }
            throw errors::TypeException(
                "Cannot assign null to non-nullable type '" + varClassName + "'. "
                "Use '" + varClassName + "?' to make it nullable.",
                location);
        }

        // MYT-720: no primitive holds null, `string` included (its default is
        // ""); null used to be let into a string, and was reported as an
        // "object" for the others.
        const std::string varTypeName = ::types::TypeConversionUtils::getTypeDisplayName(varType);
        if (isNullValue && NullableSpelling::isPrimitive(varTypeName)) {
            throw errors::TypeException(
                "Cannot assign null to primitive type '" + varTypeName + "'. Use " +
                NullableSpelling::of(varTypeName) + " to allow null.",
                location);
        }

        // Arrays may be tagged as ARRAY or OBJECT depending on context.
        bool varIsArray = (varType == value::ValueType::ARRAY) ||
                         (varType == value::ValueType::OBJECT && !varClassName.empty() &&
                          (::types::TypeConversionUtils::hasArraySuffix(varClassName) ||
                           varClassName.find("Array<") == 0));
        bool valueIsArray = (valueType == value::ValueType::ARRAY) ||
                           (valueType == value::ValueType::OBJECT && !valueClassName.empty() &&
                            (::types::TypeConversionUtils::hasArraySuffix(valueClassName) ||
                             valueClassName.find("Array<") == 0));

        if (varIsArray && valueIsArray) {
            if (!varClassName.empty() && !valueClassName.empty()) {
                validateObjectTypeAssignment(varClassName, valueClassName, location);
            }
            return;
        }

        if (varType == value::ValueType::OBJECT && valueType == value::ValueType::OBJECT) {
            if (!varClassName.empty() && !valueClassName.empty()) {
                validateObjectTypeAssignment(varClassName, valueClassName, location);
            }
            return;
        }

        validatePrimitiveToObjectAssignment(varType, varClassName, valueType, location);

        // PHASE 4: Box object → primitive auto-unboxing (the store emits the
        // unbox: BoxUnboxing). MYT-649: any other object is rejected below.
        if (valueType == value::ValueType::OBJECT &&
            ::types::TypeConversionUtils::isBoxClassFor(varType, valueClassName))
        {
            return;
        }

        validatePrimitiveTypeAssignment(varType, valueType, location);
    }
}

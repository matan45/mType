#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "TypeMirrorFactory.hpp"
#include "../../environment/registry/ConstructorDefinition.hpp"
#include "../../environment/registry/FieldDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../types/UnifiedType.hpp"

namespace reflection
{
    class ReflectionContext;

    /**
     * @brief MYT-546: the declared types of members, as reflection reports them
     *
     * Read from the definitions' UnifiedTypes (source registration and, since
     * MYT-612, .mtc / .mtcLib loading), falling back to their ParameterType /
     * ValueType where no unified type was recorded (bootstrap methods,
     * constructors, records written before MYT-612). Nullability is kept
     * apart from the type, as the definitions keep it (a `Box?` field has
     * type Box and is nullable).
     *
     * Erasure (user decision D2, Java's getReturnType rule): a bare type
     * parameter of the member's scope is its own type-variable mirror; a
     * composite that mentions one is erased — `Box<T>` to the raw `Box`,
     * `T[]` to the erasure of T (its first bound, else Object) plus `[]`.
     * The name accessors keep the declared spelling ("Box<T>", "T[]").
     */
    class MemberTypes
    {
    public:
        using TypePtr = ::types::UnifiedTypePtr;

        static TypePtr fieldType(const runtimeTypes::klass::FieldDefinition& field);
        static bool fieldNullable(const runtimeTypes::klass::FieldDefinition& field);

        static TypePtr returnType(const runtimeTypes::klass::MethodDefinition& method);
        /// The declared parameters' types, `this` excluded.
        static std::vector<TypePtr> parameterTypes(const runtimeTypes::klass::MethodDefinition& method);
        static std::vector<bool> parameterNullable(const runtimeTypes::klass::MethodDefinition& method);

        static std::vector<TypePtr> parameterTypes(const runtimeTypes::klass::ConstructorDefinition& ctor);
        static std::vector<bool> parameterNullable(const runtimeTypes::klass::ConstructorDefinition& ctor);

        /// "Box<Int>", "int[]", "T", "Map<String,Int>", "void", "lambda".
        static std::string nameOf(const TypePtr& type);

        /// The Class handle of a declared type read in `scope` (erasure above).
        static int64_t handleOf(ReflectionContext& context, const TypePtr& type,
                                const std::shared_ptr<environment::Environment>& env, const TypeScope& scope);
    };
}

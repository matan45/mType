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
        /// MYT-558: in a closed view (scope.arguments), a class type parameter
        /// is its type argument and a composite is substituted (`T[]` of
        /// Box<Int> is Int[], `List<T>` the closed List<Int>); a method's own
        /// type parameters stay type variables (and erase a composite).
        static int64_t handleOf(ReflectionContext& context, const TypePtr& type,
                                const std::shared_ptr<environment::Environment>& env, const TypeScope& scope);

        /// MYT-656: a declared supertype ("Base<T>", "List<E>") read in its
        /// declarer's scope (`ownerHandle`, the open class or interface) with
        /// a view's type arguments (null: none): substituted, then erased where
        /// it still names a type parameter (D2). `Base<String>` stays closed;
        /// `Base<T>` of an open receiver is the open Base.
        static int64_t supertypeHandle(ReflectionContext& context, const std::string& spelling, int64_t ownerHandle,
                                       const std::shared_ptr<environment::Environment>& env,
                                       const TypeScope::Arguments* arguments);

        /// MYT-558: the type argument the view binds a bare class type
        /// parameter `type` to (T -> Int); nullptr for anything else, a
        /// method's own type parameter included.
        static TypePtr argumentOf(const TypePtr& type, const TypeScope& scope);

        /// MYT-550: `type` is a bare type parameter of `scope` (`T`; not `Box<T>`, not `T[]`).
        static bool isTypeParameter(ReflectionContext& context, const TypePtr& type, const TypeScope& scope);

        /// MYT-550: the name a runtime check tests a value against (Java's
        /// erasure): a type parameter as its first bound's raw class (Object
        /// when unbounded), a parameterized type as its raw class ("Box"), an
        /// array that mentions a type parameter as "Object" (any array), any
        /// other type as declared ("int", "Label", "int[]", "lambda").
        static std::string erasedName(ReflectionContext& context, const TypePtr& type, const TypeScope& scope);

        /// MYT-550: the Class handle of `type`'s full erasure (erasedName as a
        /// handle): a getMethod(name, Class[]) argument may name it instead
        /// of the declared type ("Object" for `T`, "Box" for `Box<Int>`).
        static int64_t erasedHandleOf(ReflectionContext& context, const TypePtr& type,
                                      const std::shared_ptr<environment::Environment>& env, const TypeScope& scope);
    };
}

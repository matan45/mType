#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "TypeValidator.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::types
{
    /**
     * The type arguments that a call without explicit ones gets from its
     * arguments, then from what its result is used for:
     * `id(new Int(5))` of `function <T> id(T v): T` is `id<Int>`.
     *
     * An argument for a `List<T>` or a `T[]` says exactly what T is. Without
     * one, an argument for a plain `T` says that T is its type or a supertype:
     * two of them give their nearest common supertype, unless that is only
     * Object. The language server asks it too.
     */
    class TypeArgumentInference
    {
    public:
        using Bindings = std::unordered_map<std::string, std::string>;

        TypeArgumentInference(const environment::Environment& environment, const TypeValidator& validator);

        // `argumentTypes` as the caller sees them, "" for one that is not
        // known. A type parameter that no argument binds is left out. Throws a
        // TypeException when the arguments give one type parameter two types.
        Bindings fromArguments(const bytecode::BytecodeProgram::FunctionMetadata& function,
                             const std::vector<std::string>& argumentTypes,
                             const errors::SourceLocation& location) const;

        // What a call gives, in the type parameters of the callee.
        struct Result
        {
            const std::vector<std::string>& typeParameters;
            std::string type;
        };
        // Binds what the arguments left open to what `expectedType` says. Throws
        // a TypeException when it says something else and the result does not fit.
        void applyExpectedType(const Result& result, const std::string& expectedType, Bindings& bindings,
                               const errors::SourceLocation& location) const;

        // The type parameters of `function` that `bindings` leaves open.
        static std::vector<std::string> openIn(const bytecode::BytecodeProgram::FunctionMetadata& function,
                                               const Bindings& bindings);

        // The error for them. `kind` is "function" or "method", `name` the
        // callee as the call names it.
        static errors::TypeException notInferred(const std::vector<std::string>& typeParameters,
                                                 const std::string& kind, const std::string& name,
                                                 const errors::SourceLocation& location);

    private:
        const environment::Environment& environment;
        const TypeValidator& validator;

        // `<T extends Comparable<T>>` and an Employee, whose parent Person is the
        // Comparable<Person>: T is Person, which an Employee is too.
        void widenToOwnBounds(const bytecode::BytecodeProgram::FunctionMetadata& function, const Bindings& exact,
                              Bindings& bindings) const;
        // There is no `int?`: a type parameter that the function uses as `T?`
        // stands for the box class.
        void boxNullable(const bytecode::BytecodeProgram::FunctionMetadata& function, Bindings& bindings) const;
        // `type` seen as the class or interface that `pattern` names.
        std::string projectedTo(const std::string& pattern, const std::string& type) const;
        std::string commonType(const std::string& left, const std::string& right) const;
        bool fits(const std::string& target, const std::string& source) const;
        bool isBoxOf(const std::string& box, const std::string& primitive) const;
    };
}

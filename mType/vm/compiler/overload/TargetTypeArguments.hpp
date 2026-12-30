#pragma once
#include <optional>
#include <string>
#include <vector>
#include "OverloadResolver.hpp"
#include "../types/TypeArgumentInference.hpp"

namespace vm::compiler::overload
{
    /**
     * MYT-752: the type arguments of a call that its target says, for one whose
     * arguments alone say others, or none: `Box<Animal> b = box(new Dog());` is
     * a `box<Animal>(...)`. They count when every argument fits its parameter
     * with them: a Dog is an Animal, but a `Box<Dog>` is no `Box<Animal>`.
     */
    class TargetTypeArguments
    {
    public:
        using Function = bytecode::BytecodeProgram::FunctionMetadata;
        using Bindings = types::TypeArgumentInference::Bindings;

        struct Arguments
        {
            std::vector<value::ParameterType> types;
            std::vector<std::string> names; // as TypeArgumentInference::fromArguments takes them
        };

        // Borrows the environment. `caller` needs a validator.
        TargetTypeArguments(const environment::Environment& environment, OverloadResolver::Caller caller);

        // What `target` says of the type parameters of `callee`, whose types are
        // in the names of the caller and whose result is a `resultType`, and
        // what the arguments say of the others. nullopt when it says nothing, or
        // when an argument or a bound does not allow it.
        std::optional<Bindings> of(const Function& callee, const std::string& resultType, const std::string& target,
                                   const Arguments& arguments) const;

        // The same with the type arguments that are `given`.
        std::optional<Bindings> with(const Bindings& given, const Function& callee, const Arguments& arguments) const;

        // Whether every argument fits its parameter. One of unknown type does,
        // and so does any for a type parameter that is not in `bindings`.
        bool fits(const Bindings& bindings, const Function& callee,
                  const std::vector<value::ParameterType>& argumentTypes) const;

    private:
        const environment::Environment& environment;
        OverloadResolver::Caller caller;

        bool takes(value::ParameterType parameter, value::ParameterType argument,
                   const OverloadResolver::TypeParameterNames& open) const;
        bool takesElements(const value::ParameterType& array, const std::vector<value::ParameterType>& elements,
                           const OverloadResolver::TypeParameterNames& open) const;
        // `callee` with the `given` type arguments put in.
        static Function boundCallee(const Function& callee, const Bindings& given);
    };
}

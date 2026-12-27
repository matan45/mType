#pragma once
#include <string>
#include <unordered_map>
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::compiler::overload
{
    /**
     * MYT-752: `new K<>(...)` seen as the call of a generic function: the
     * constructor `(T item)` of a `K<T>` as `<T> k(T item): K<T>`. What its
     * type arguments are is found as for such a call.
     */
    class DiamondCallee
    {
    public:
        using Function = bytecode::BytecodeProgram::FunctionMetadata;
        using Constructor = runtimeTypes::klass::ConstructorDefinition;
        using Bindings = std::unordered_map<std::string, std::string>;

        // Borrows both. `constructor` is null for a class that declares none.
        DiamondCallee(const environment::Environment& environment, const runtimeTypes::klass::ClassDefinition& classDef,
                      const Constructor* constructor);

        // Its type parameters are renamed (TypeParameterRename): the code around
        // the call may use their names for other types.
        const Function& asFunction() const { return function; }

        // What `inferred`, in the names of asFunction(), says of the type
        // parameters of the class, in theirs. A primitive counts as its box
        // class; what cannot be a type argument of a class is left out.
        Bindings typeArguments(const Bindings& inferred) const;

        // "K<Dog>"; "K<>" when one is missing in `typeArguments`.
        std::string typeOf(const Bindings& typeArguments) const;

    private:
        const environment::Environment& environment;
        const runtimeTypes::klass::ClassDefinition& classDef;
        Function function;

        // "" for a type that is none.
        std::string asTypeArgument(const std::string& typeParameter, const std::string& type) const;
    };
}

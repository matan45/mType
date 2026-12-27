#pragma once
#include <optional>
#include <string>
#include <vector>
#include "OverloadResolver.hpp"
#include "../types/GenericBoundChecker.hpp"
#include "../types/TypeArgumentInference.hpp"
#include "../../../ast/GenericTypeParameter.hpp"

namespace vm::compiler::overload
{
    /**
     * Whether the type arguments that a call gives an overload, written or said
     * by its arguments, are in the bounds of its type parameters. One whose
     * bound they break is no candidate: `f(1, 2)` runs `<T> f(T a, T b)`, not
     * the `<T extends Animal> f(T a, int b)` that takes the second argument
     * better.
     */
    class CandidateBounds
    {
    public:
        struct Candidate
        {
            std::string name;  // for messages: "'f(T,int)'"
            // The type parameters that the call binds, not those in `bindings`:
            // what the receiver says of the others that the declaration names.
            const std::vector<ast::GenericTypeParameter>& typeParameters;
            OverloadResolver::TypeBindings bindings;
            const std::vector<std::pair<std::string, value::ParameterType>>& parameters;
        };

        // Borrows both. `validator` knows the type parameters of the code the call is in.
        CandidateBounds(const environment::Environment& environment, const types::TypeValidator& validator);

        // Whether there is anything to ask `violation`.
        static bool hasBounds(const std::vector<ast::GenericTypeParameter>& typeParameters);

        // What is wrong: "Type argument 'Int' of 'f(T,int)' does not satisfy
        // 'T extends Animal'". `typeArguments` are the written ones, if any.
        std::optional<std::string> violation(const Candidate& candidate,
                                             const std::vector<value::ParameterType>& argumentTypes,
                                             const std::vector<std::string>& typeArguments = {}) const;

        // What is wrong whatever the type arguments are: one of the arguments
        // is out of a bound alone. For `new K<>(dog, cat)`, whose type
        // arguments its target says: a `K<Animal>` takes both.
        std::optional<std::string> violationOfAny(const Candidate& candidate,
                                                  const std::vector<value::ParameterType>& argumentTypes) const;

    private:
        using Callee = bytecode::BytecodeProgram::FunctionMetadata;
        using Bindings = types::TypeArgumentInference::Bindings;

        const environment::Environment& environment;
        const types::TypeValidator& validator;

        // The candidate in the types of the caller, who may use the names of
        // its type parameters for others: they are renamed (TypeParameterRename).
        static Callee seenByCaller(const Candidate& candidate);

        // What the arguments say of the type parameters. When they disagree, no
        // type argument suits them all: then what each of them says alone.
        std::vector<Bindings> inferred(const Callee& callee,
                                       const std::vector<value::ParameterType>& argumentTypes) const;
        // One for each of the types that an argument has.
        std::vector<Bindings> saidAlone(const Callee& callee,
                                        const std::vector<std::vector<std::string>>& argumentTypes) const;
        // nullopt when they disagree. "" for an argument that says nothing.
        std::optional<Bindings> saidBy(const Callee& callee, const std::vector<std::string>& argumentTypes) const;

        // The first of `given` that is out of the callee's bounds.
        std::optional<std::string> brokenBy(const std::vector<Bindings>& given, const Callee& callee,
                                            const std::string& name) const;

        // The type parameters of the caller that `types` name, with their bounds.
        types::GenericBoundChecker::Scope scopeOf(std::vector<std::string> types) const;
    };
}

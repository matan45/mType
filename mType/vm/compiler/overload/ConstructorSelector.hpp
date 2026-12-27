#pragma once
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "ConstructorRanking.hpp"
#include "../visitors/CompilerContext.hpp"
#include "../visitors/ParameterValidator.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::compiler::overload
{
    /**
     * MYT-721: which constructor `new X(...)`, `super(...)` and `this(...)` run.
     *
     * Of the constructors taking that many arguments, the ones that accept
     * them, ranked by ConstructorRanking. They have to keep the bounds of the
     * type parameters that the call leaves open too (`new Box<>(...)`).
     * `new` used to take the first that accepted them, super/this checked
     * nothing, and the VM chose again by value tags: `new C(new B())` ran
     * C(A) when C(A) came first. The instruction now names the choice
     * (appendSignature). A constructor that may not be called where the code
     * stands counts only when no other one accepts the arguments (MYT-750).
     */
    class ConstructorSelector
    {
    public:
        using Arguments = std::vector<std::unique_ptr<ast::ASTNode>>;
        using Constructor = ConstructorRanking::Constructor;
        using Bindings = ConstructorRanking::Bindings;
        using TypeParameterNames = ConstructorRanking::TypeParameterNames;

        ConstructorSelector(visitors::CompilerContext& context, visitors::ParameterValidator& validator);

        // nullptr when the class declares none of that arity. Throws when none
        // accepts the arguments, or several do equally well. `bindings` are the
        // class's type arguments ({T: Int}); `typeParameters` the names that
        // may stay unbound in a parameter type.
        const Constructor* select(const runtimeTypes::klass::ClassDefinition& classDef, const Arguments& arguments,
                                  const Bindings& bindings, const TypeParameterNames& typeParameters,
                                  const ast::SourceLocation& location) const;

        // Adds the operand naming `constructor` when its class has several of
        // that arity; otherwise the instruction stays as it was.
        static void appendSignature(visitors::CompilerContext& context, std::vector<uint64_t>& operands,
                                    const runtimeTypes::klass::ClassDefinition& classDef,
                                    const Constructor* constructor);

    private:
        // The parameters of `select`.
        struct Call
        {
            const runtimeTypes::klass::ClassDefinition& classDef;
            const Arguments& arguments;
            const Bindings& bindings;
            const TypeParameterNames& typeParameters;
            const ast::SourceLocation& location;
        };

        // Why constructors do not accept the arguments.
        struct Refusal
        {
            std::exception_ptr mismatch;  // of the last one
            std::vector<std::string> brokenBounds;
        };

        visitors::CompilerContext& ctx;
        visitors::ParameterValidator& validator;

        // The constructors `select` ranks; none when the class has none of that arity.
        std::vector<const Constructor*> usableFor(const Call& call) const;
        // Those of them that accept the arguments.
        std::vector<const Constructor*> accepting(const std::vector<const Constructor*>& candidates, const Call& call,
                                                  Refusal& refusal) const;
        // What is wrong with the types that the arguments give the type
        // parameters of the class which the call leaves open.
        std::optional<std::string> brokenBound(const Constructor& constructor, const Call& call) const;
        // The error for arguments that none of the constructors accepts.
        [[noreturn]] void refuse(const std::vector<const Constructor*>& constructors, const Call& call,
                                 const Refusal& refusal) const;
        // The one of several usable constructors to run.
        const Constructor* choose(const std::vector<const Constructor*>& usable, const Call& call) const;
        // Borrows from the call. A T of the code around it may stand for null.
        ConstructorRanking ranking(const Call& call) const;
        std::vector<std::string> argumentNames(const Arguments& arguments) const;
        static std::vector<std::string> signatures(const std::vector<const Constructor*>& constructors);
    };
}
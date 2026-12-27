#pragma once
#include <exception>
#include <functional>
#include <memory>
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
     * them, ranked by ConstructorRanking. For `new Box<>(...)` each of them
     * has the type arguments that are found for it.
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

        // A constructor, and what the type parameters of its class are ({T: Int}).
        struct Choice
        {
            const Constructor* constructor;
            Bindings bindings;
        };

        // Finds the type arguments that `new Box<>(...)` gives the class with a
        // constructor. Throws a TypeException when it cannot be called.
        using FindTypeArguments = std::function<Bindings(const Constructor&)>;

        // No constructor when the class declares none of that arity. Throws when
        // none accepts the arguments, or several do equally well. `bindings` are
        // the written type arguments. A type parameter that has none may stand
        // for any type.
        Choice select(const runtimeTypes::klass::ClassDefinition& classDef, const Arguments& arguments,
                      const Bindings& bindings, const ast::SourceLocation& location,
                      const FindTypeArguments& findTypeArguments = {}) const;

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
            const ast::SourceLocation& location;
            const FindTypeArguments& findTypeArguments;
        };

        // Why constructors do not accept the arguments.
        struct Refusal
        {
            std::exception_ptr mismatch;  // of the last one
            std::vector<std::string> typeArguments;  // what is wrong with those found
        };

        visitors::CompilerContext& ctx;
        visitors::ParameterValidator& validator;

        // The constructors `select` ranks; none when the class has none of that arity.
        std::vector<Choice> usableFor(const Call& call) const;
        // Those of them that accept the arguments.
        std::vector<Choice> accepting(const std::vector<const Constructor*>& candidates, const Call& call,
                                      Refusal& refusal) const;
        // The type arguments for one of them.
        Bindings typeArgumentsFor(const Constructor& constructor, const Call& call, Refusal& refusal) const;
        TypeParameterNames openTypeParameters(const Call& call, const Bindings& bindings) const;
        // The error for arguments that none of the constructors accepts.
        [[noreturn]] void refuse(const std::vector<const Constructor*>& constructors, const Call& call,
                                 const Refusal& refusal) const;
        // The one of several usable constructors to run.
        Choice choose(const std::vector<Choice>& usable, const Call& call) const;
        // Those that no other one beats, each ranked with its type arguments.
        std::vector<ConstructorRanking::Ranked> bestOf(const std::vector<Choice>& usable,
                                                       const std::vector<value::ParameterType>& argumentTypes,
                                                       const Call& call) const;
        // Borrows both. A T of the code around the call may stand for null.
        ConstructorRanking ranking(const Bindings& bindings, const TypeParameterNames& typeParameters) const;
        std::vector<std::string> argumentNames(const Arguments& arguments) const;
        static std::vector<std::string> signatures(const std::vector<const Constructor*>& constructors);
    };
}
#pragma once
#include <exception>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "OverloadResolver.hpp"
#include "../visitors/CompilerContext.hpp"
#include "../visitors/ParameterValidator.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::compiler::overload
{
    /**
     * MYT-721: which constructor `new X(...)`, `super(...)` and `this(...)` run.
     *
     * Of the constructors taking that many arguments, the ones that accept
     * them, ranked by conversion like method overloads (OverloadResolver).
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
        using Constructor = runtimeTypes::klass::ConstructorDefinition;
        using Bindings = std::unordered_map<std::string, std::string>;
        using TypeParameterNames = std::unordered_set<std::string>;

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
        struct Ranked
        {
            const Constructor* constructor;
            CandidateMatch match;
            bool complete;  // every argument's conversion is known
            bool takesLambdas;
        };

        visitors::CompilerContext& ctx;
        visitors::ParameterValidator& validator;

        // The constructors `select` ranks; none when the class has none of that arity.
        std::vector<const Constructor*> usableFor(const runtimeTypes::klass::ClassDefinition& classDef,
                                                  const Arguments& arguments, const Bindings& bindings,
                                                  const TypeParameterNames& typeParameters,
                                                  const ast::SourceLocation& location) const;
        // Those of them that accept the arguments. `mismatch` is why the last one did not.
        std::vector<const Constructor*> accepting(const std::vector<const Constructor*>& candidates,
                                                  const Arguments& arguments, const Bindings& bindings,
                                                  const TypeParameterNames& typeParameters,
                                                  const ast::SourceLocation& location,
                                                  std::exception_ptr& mismatch) const;
        // The error for arguments that none of the constructors accepts.
        [[noreturn]] void refuse(const std::vector<const Constructor*>& constructors, const std::string& className,
                                 const Arguments& arguments, const Bindings& bindings,
                                 const TypeParameterNames& typeParameters, const ast::SourceLocation& location,
                                 const std::exception_ptr& mismatch) const;
        // The one of several usable constructors to run.
        const Constructor* choose(const std::string& className, const std::vector<const Constructor*>& usable,
                                  const Arguments& arguments, const Bindings& bindings,
                                  const TypeParameterNames& typeParameters, const ast::SourceLocation& location) const;
        // The best of them, several when they tie; none when a lambda fits none.
        std::vector<Ranked> bestOf(const std::vector<const Constructor*>& usable, const Arguments& arguments,
                                   const Bindings& bindings, const TypeParameterNames& typeParameters) const;
        Ranked rank(const Constructor& constructor, const std::vector<value::ParameterType>& argumentTypes,
                    const Bindings& bindings, const TypeParameterNames& typeParameters) const;
        std::vector<std::string> argumentNames(const Arguments& arguments) const;
        static std::vector<std::string> signatures(const std::vector<const Constructor*>& constructors);
    };
}

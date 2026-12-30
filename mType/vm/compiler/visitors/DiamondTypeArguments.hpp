#pragma once
#include <optional>
#include <string>
#include "CompilerContext.hpp"
#include "../overload/DiamondCallee.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-752: the type arguments of `new K<>(...)`, found as those of a call of
     * a generic function: what its arguments say, then what it is used for. It
     * makes the same object as `new K<Dog>(...)` when they are known; one that
     * nothing says stays open, as in `print(new K<>())`.
     */
    class DiamondTypeArguments
    {
    public:
        using Constructor = overload::DiamondCallee::Constructor;
        using Bindings = overload::DiamondCallee::Bindings;

        // Borrows all of them.
        DiamondTypeArguments(const CompilerContext& context, const runtimeTypes::klass::ClassDefinition& classDef,
                             const ast::nodes::classes::NewNode& created);

        // {T: Dog} with this constructor; null for a class that declares none.
        // Throws a TypeException when the arguments and the use disagree, or
        // when a type is out of a bound.
        Bindings with(const Constructor* constructor) const;

        // "K<Dog>"; "K<>" while one is open.
        std::string typeOf(const Bindings& typeArguments) const;

    private:
        const CompilerContext& ctx;
        const runtimeTypes::klass::ClassDefinition& classDef;
        const ast::nodes::classes::NewNode& created;

        using Function = overload::DiamondCallee::Function;

        // What is still open, after the target too, is Object for a literal of
        // several classes, as for a call; not where a bound forbids it.
        void takeObjectsOfLiterals(const Function& callee, Bindings& inferred) const;

        // The message when `inferred`, in the names of `callee`, is out of a
        // bound. `owner` is "'K<Rock>'", for the message.
        std::optional<std::string> brokenBound(const std::string& owner, const Function& callee,
                                               const Bindings& inferred) const;

        // Throws it.
        void requireBounds(const std::string& owner, const Function& callee, const Bindings& inferred) const;
        // The same for what the arguments alone say, whatever the target does.
        void requireBoundsOfArguments(const std::string& owner, const Function& callee) const;
    };
}

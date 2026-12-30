#pragma once

#include <memory>
#include <string>
#include <vector>
#include "../../../ast/nodes/classes/InterfaceNode.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/BoundSignature.hpp"
#include "../../../environment/registry/InterfaceAncestor.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"

namespace vm::compiler::registration
{
    /**
     * Checks a method an interface declares again against the interfaces it
     * extends. The rule is the one a class implementing both must meet
     * (InterfaceRegistrar), since the same method answers for both: equal
     * types, null accepted where the inherited method accepts it and returned
     * only where it does. A mismatch made the interface impossible to
     * implement, which only its first class reported.
     */
    class InterfaceRedeclarationValidator
    {
    public:
        explicit InterfaceRedeclarationValidator(std::shared_ptr<environment::Environment> environment);

        // Throws a TypeException at the offending method. Needs every
        // interface registered.
        void validate(const ast::nodes::classes::InterfaceNode& node) const;

    private:
        using Signature = runtimeTypes::klass::MethodSignature;
        using Ancestor = runtimeTypes::klass::InterfaceAncestor;
        using BoundSignature = runtimeTypes::klass::BoundSignature;

        // One redeclaration, as written and bound.
        struct Pair
        {
            const ast::nodes::classes::InterfaceNode& node;
            const Signature& own;
            const Ancestor& ancestor;
            const Signature& inherited;
            BoundSignature boundOwn;
            BoundSignature boundInherited;
        };

        std::shared_ptr<environment::Environment> environment;

        static Pair match(const ast::nodes::classes::InterfaceNode& node, const Signature& own,
                          const Ancestor& ancestor, const Signature& inherited);
        static void requireParameters(const Pair& pair);
        static void requireReturnType(const Pair& pair);
        [[noreturn]] static void fail(const Pair& pair, const std::string& what, const std::string& declared,
                                      const std::string& required);
    };
}

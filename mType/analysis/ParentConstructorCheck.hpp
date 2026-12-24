#pragma once

#include <vector>
#include "../ast/nodes/classes/ClassNode.hpp"
#include "../errors/InheritanceException.hpp"

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace analysis
{
    /// A constructor runs one of the parent class: the one its `: super(...)`
    /// names, else the one without parameters. A parent that has only others
    /// was not run at all, which left null in its fields. A constructor that
    /// starts with `this(...)` leaves the parent to the one it calls.
    /// Shared by the compiler and the language server.
    class ParentConstructorCheck
    {
    public:
        /// The errors of `node`, whose parent class is `parent`: each at its
        /// constructor, or at the class when that declares none.
        static std::vector<errors::InheritanceException> check(
            const ast::nodes::classes::ClassNode& node, const runtimeTypes::klass::ClassDefinition& parent);
    };
}

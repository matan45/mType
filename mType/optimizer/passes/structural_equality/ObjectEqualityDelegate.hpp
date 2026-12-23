#pragma once

#include "../../../ast/NodeClassesDeclaration.hpp"
#include <memory>

namespace optimizer::passes::structural_equality
{
    // MYT-726: the synthetic hashCode() / equals(Object) of a class that is not
    // synthesized field by field (generic, abstract, a field type the codegen
    // does not take) but whose ancestor is. Without a pair of its own it would
    // inherit the ancestor's, which knows nothing of its fields. The bodies
    // call Object's native defaults, which cover every field of the object.
    class ObjectEqualityDelegate
    {
    public:
        // hashCode(): int { return __defaultHashCode(this); }
        static std::unique_ptr<ast::MethodNode> buildHashCodeMethod();

        // equals(Object other): bool { return __defaultEquals(this, other); }
        static std::unique_ptr<ast::MethodNode> buildEqualsMethod();
    };
}

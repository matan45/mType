#pragma once
#include <string>
#include "../../../errors/SourceLocation.hpp"

namespace environment { class Environment; }
namespace runtimeTypes::klass { class ConstructorDefinition; }

namespace vm::compiler::types
{
    /**
     * MYT-543: `new X(...)`, `super(...)` and `this(...)` must see the
     * constructor they run: a private one only from inside its class, a
     * protected one from there or a subclass. The same rule the run time applies
     * (ObjectInstanceHelper_New), checked before it so that such a call fails
     * even when it never runs. Shared by the compiler and the language server.
     */
    class ConstructorAccess
    {
    public:
        // Throws an AccessViolationException when code in the class `caller`,
        // "" for code outside of classes, may not run `constructor` of
        // `className`.
        static void require(const environment::Environment& environment, const std::string& className,
                            const runtimeTypes::klass::ConstructorDefinition& constructor, const std::string& caller,
                            const errors::SourceLocation& location);
    };
}

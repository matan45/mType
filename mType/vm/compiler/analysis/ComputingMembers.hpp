#pragma once

#include <string>
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace vm::compiler::analysis
{
    /**
     * MYT-747: the members of a value class that only compute, as
     * `Vec scale(float f) { return new Vec(this.x * f, this.y * f); }` does,
     * and constructors that only fill the new object. A value class has no
     * subclass, so EffectScan knows what such a call runs:
     * `this.pos.move(this.vel.scale(dt))` need not keep the argument to read
     * its receiver after it.
     * The answer errs towards "does more": a loop, a call of any method or
     * function and a `+` that may call a toString() count as more. So does
     * every member of a class loaded from bytecode, which has no body here.
     */
    class ComputingMembers
    {
    public:
        // Marks them on `classDef`, the registered form of `classNode`.
        static void mark(const ast::ClassNode& classNode, runtimeTypes::klass::ClassDefinition& classDef,
                         const environment::Environment& environment);

        // Whether every constructor of a value class, or every method `name`
        // it has, is marked.
        static bool constructorsOnlyFill(const runtimeTypes::klass::ClassDefinition& valueClass);
        static bool methodsOnlyCompute(const runtimeTypes::klass::ClassDefinition& valueClass,
                                       const std::string& name);
    };
}

#pragma once

#include <string>
#include <unordered_set>
#include <vector>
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
     * MYT-631: which instance methods of a value class change `this`.
     *
     * A call `p.bump()` on a value-class variable runs on an instance built
     * from p's value. When bump assigns a field of `this`, the changed value
     * has to be stored back into p (C#'s rule for a struct). Doing that for
     * every call would make each `x.size()` on a value object pay for a
     * conversion and a store, so the compiler does it only for the methods
     * this analysis names.
     *
     * A method changes `this` when its body
     *  - assigns a field of `this` (`this.x = v`, `x = v`, `this.x++`,
     *    `this.inner.x = v`), also inside a lambda it creates;
     *  - calls, on `this`, another method of the class that changes `this`;
     *  - calls a method on a field whose class is a value class with such a
     *    method of that name, or is a class not registered yet (the call
     *    writes the field's changed value back into `this`). A field of a
     *    primitive, array, interface or type-parameter type never counts:
     *    no call on it is written back.
     * A bare name is a field unless a parameter or a local declared before
     * it in an open scope has that name (`float w = this.w; w = 1.0;`
     * stores the local): a method flagged for that could not be called on a
     * final variable.
     * The answer errs towards "changes": an unknown statement kind counts
     * as a change. A wrong "changes" costs time (and refuses the call on a
     * final variable); a wrong "does not" would lose a write.
     */
    class ValueThisMutation
    {
    public:
        static std::unordered_set<const ast::MethodNode*> mutatingMethods(
            const ast::ClassNode& classNode, const environment::Environment& environment);

        // Whether `classDef` declares a method `method` that changes `this`
        // (any overload: a write-back after one that changed nothing stores
        // the same value).
        static bool hasMutatingMethod(const runtimeTypes::klass::ClassDefinition& classDef,
                                      const std::string& method);

        // Whether `v.f1.f2.method()` replaces the value object in variable
        // `v` of class `rootClass`: every field on the way (`fields`,
        // outermost first) holds a value object, and the last one's class
        // has a `method` that changes `this`.
        static bool callChangesVariable(const std::string& rootClass, const std::vector<std::string>& fields,
                                        const std::string& method, const environment::Environment& environment);
    };
}

#pragma once
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace runtimeTypes::klass { class ClassDefinition; class ConstructorDefinition; }

namespace vm::compiler::visitors
{
    /**
     * Phase 3 (allocation perf): flags constructors whose bytecode only copies
     * arguments into the class's own fields, so NEW copies them directly and
     * skips the call (interpreter, createObject, NEW_STACK, JIT cache).
     *
     * MYT-610: the fast path must do exactly what the bytecode does. It now
     * includes the auto-bound parameters (`constructor(int k) {}` left k at
     * 0), and a constructor is refused when its bytecode does more than copy:
     *  - a field of the class has an initializer (`int x = 5;` was lost);
     *  - a copy needs a conversion: int -> float, boxing or unboxing (the
     *    raw int was stored);
     *  - the implicit super() runs a parent constructor that is not trivially
     *    empty (the parent's constructor body was skipped).
     * A class without constructors gets a trivially empty default one when
     * the same rules hold, so its subclasses keep the fast path.
     */
    class TrivialConstructorMarker
    {
    public:
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;

        static void mark(const ast::ClassNode& classNode, const ClassPtr& classDef);

        // The implicit super() of a constructor of `classDef` runs nothing:
        // the parent has no 0-argument constructor, or that one is trivially
        // empty. MYT-611: also asked when a class is loaded from bytecode
        // (services::LoadedDefinitionFacts).
        static bool superConstructorIsEmpty(const ClassPtr& classDef);

        // `ctor` is flagged trivially empty: running it does nothing (no
        // initializer, no body, an empty chain above it). Unknown (not marked
        // yet, or no record) counts as not empty. MYT-498: the compiler skips
        // an implicit super() to such a constructor.
        static bool constructorIsEmpty(const runtimeTypes::klass::ConstructorDefinition* ctor);

    private:
        using Assignments = std::vector<std::pair<std::string, size_t>>;

        static bool classAllowsFastPath(const ast::ClassNode& classNode, const ClassPtr& classDef);
        static bool hasFinalInstanceFields(const ClassPtr& classDef);
        static std::optional<Assignments> fastPathAssignments(const ast::ClassNode& classNode,
                                                              const ast::nodes::classes::ConstructorNode& ctor,
                                                              const ClassPtr& classDef);
        static bool needsConversion(const ast::nodes::classes::ConstructorNode& ctor,
                                    const ClassPtr& classDef, const Assignments& assignments);
    };
}

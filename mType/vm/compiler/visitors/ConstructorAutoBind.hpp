#pragma once
#include <cstddef>
#include <string>
#include <utility>
#include <vector>
#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../value/ParameterType.hpp"

namespace vm::compiler::visitors
{
    // A constructor parameter bound to the same-named field of the class.
    struct AutoBoundField
    {
        std::string fieldName;
        size_t parameterIndex;
    };

    /**
     * MYT-610: the parameters a constructor binds to same-named fields before
     * super() runs (`constructor(int k) {}` sets this.k). The one rule behind
     * the constructor's bytecode (compileConstructor) and the trivial-
     * constructor fast path (TrivialConstructorMarker), which skips that
     * bytecode and used to drop the binding.
     */
    class ConstructorAutoBind
    {
    public:
        using Parameters = std::vector<std::pair<std::string, value::ParameterType>>;

        // The class's own non-static, non-final fields named like a parameter,
        // in parameter order. Final fields are left to their initializer or an
        // explicit `this.X = ...`: an auto-bound first write would trip the
        // instance-final check on the user's assignment.
        static std::vector<AutoBoundField> boundFields(const ast::ClassNode& classNode,
                                                       const Parameters& parameters);
    };
}

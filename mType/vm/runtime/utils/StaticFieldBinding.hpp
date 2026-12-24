#pragma once
#include <cstddef>
#include <string>
#include "FieldBinding.hpp"

namespace environment::registry { class ClassRegistry; }

namespace vm::runtime::utils
{
    /**
     * The static field that a GET_STATIC or a SET_STATIC names
     * ("Class::field"). Both tiers look it up here, on every access: the
     * value lives in the class's one FieldDefinition, which reflection and
     * plugins write too.
     */
    struct StaticFieldBinding
    {
        FieldBinding field;
        std::string name;

        // For the instruction at `ip`; throws its error when the class has no
        // such static field.
        static StaticFieldBinding resolve(const environment::registry::ClassRegistry& classes,
                                          const bytecode::BytecodeProgram& program, size_t ip);

        // A static final field takes one store, its initializer's.
        void requireAssignable(const bytecode::BytecodeProgram& program, size_t ip) const;
    };
}

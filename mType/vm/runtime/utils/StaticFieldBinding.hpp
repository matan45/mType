#pragma once
#include <cstddef>
#include <string>
#include "FieldBinding.hpp"

namespace environment::registry { class ClassRegistry; }

namespace vm::runtime::utils
{
    /**
     * The static field that a GET_STATIC or a SET_STATIC names
     * ("Class::field"). The value is not in here: it lives in the class's one
     * FieldDefinition, which reflection and plugins write too.
     */
    struct StaticFieldBinding
    {
        FieldBinding field;
        std::string name;

        // Looks the field of the instruction at `ip` up by its name; throws the
        // instruction's error when the class has no such static field. An
        // access asks StaticFieldBindings, which does this once.
        static StaticFieldBinding resolve(const environment::registry::ClassRegistry& classes,
                                          const bytecode::BytecodeProgram& program, size_t ip);

        // A static final field takes one store, its initializer's.
        void requireAssignable(const bytecode::BytecodeProgram& program, size_t ip) const;
    };
}

#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include "../../../value/ValueShim.hpp"

namespace environment { class Environment; }
namespace vm::bytecode { class BytecodeProgram; }

namespace vm::runtime::utils
{
    /**
     * What GET_ITERATOR does with the source of a for-each before the script's
     * iterator() runs. Both tiers call it.
     */
    class LoopSource
    {
    public:
        // The operand of GET_ITERATOR: what the compiler knows of the source.
        enum Kind : uint64_t
        {
            ITERABLE = 0,
            // An ArrayList, whose array the loop indexes. Its iterator is only
            // asked for when the class has an iterator() of its own.
            LIST = 1,
            // Typed Object or by a type parameter: an array, an Iterable or
            // something that is neither.
            UNTYPED = 2
        };

        // The iterator, or the null of a list the loop indexes. Empty when
        // iterator() of `source` has to run. `ip` is the place in `program` of
        // what goes wrong: a null source, or an untyped one that is neither.
        static std::optional<value::Value> open(const value::Value& source, uint64_t kind,
                                                const bytecode::BytecodeProgram* program, size_t ip,
                                                const std::shared_ptr<environment::Environment>& env);
    };
}

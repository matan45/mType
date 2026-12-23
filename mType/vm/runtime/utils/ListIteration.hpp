#pragma once

#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    // A for-each over an `ArrayList` variable indexes the list's array. That is
    // what ArrayList.iterator() walks, so it holds for an object whose class
    // inherits that method, not for one whose class overrides it.
    class ListIteration
    {
    public:
        // Whether the class of `list` has an iterator() of its own.
        static bool overridesIterator(const value::Value& list);
    };
}

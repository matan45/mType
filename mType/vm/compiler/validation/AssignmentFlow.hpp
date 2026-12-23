#pragma once

#include <cstddef>
#include <set>

namespace vm::compiler::validation
{
    /**
     * MYT-735: what is known at one point of a body: the variables some path
     * reaches it without having assigned (by index), or that no path does.
     */
    struct AssignmentFlow
    {
        bool reachable = true;
        std::set<size_t> unassigned;

        static AssignmentFlow unreachable()
        {
            return {false, {}};
        }

        // Where this path and `other` meet.
        void join(const AssignmentFlow& other)
        {
            reachable = reachable || other.reachable;
            unassigned.insert(other.unassigned.begin(), other.unassigned.end());
        }

        void clear()
        {
            *this = unreachable();
        }
    };
}

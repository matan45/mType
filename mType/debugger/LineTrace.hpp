#pragma once

#include <cstddef>
#include <vector>
#include "../errors/SourceLocation.hpp"

namespace debugger
{
    /**
     * MYT-757: the line each running call is at. A breakpoint is hit when a
     * call comes to its line: not again while the line goes on (it does after
     * every call it makes), but again in the next round of a loop and in the
     * next call of the function.
     */
    class LineTrace
    {
    public:
        // The call at `depth` (how many there are below it) is at `place`.
        // False when it was at this line already. The calls above have ended.
        bool enter(std::size_t depth, const errors::SourceLocation& place);

        // A new call starts at `depth`: it has been at no line yet.
        void start(std::size_t depth);

    private:
        std::vector<errors::SourceLocation> lines;
    };
}

#include "LineTrace.hpp"

namespace debugger
{
    bool LineTrace::enter(std::size_t depth, const errors::SourceLocation& place)
    {
        lines.resize(depth + 1);
        auto& current = lines[depth];
        if (current.getLine() == place.getLine() && current.getFilename() == place.getFilename())
        {
            return false;
        }
        current = place;
        return true;
    }

    void LineTrace::start(std::size_t depth)
    {
        if (lines.size() > depth) lines.resize(depth);
    }
}

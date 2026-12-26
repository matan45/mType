#pragma once

#include <vector>

namespace debugger
{
    class CallFrame;

    /**
     * MYT-757: the calls of the script, as its VM knows them. A second list
     * kept by the debugger went wrong at every exception that left a function.
     * To be asked on the script's thread only.
     */
    class IScriptCalls
    {
    public:
        virtual ~IScriptCalls() = default;

        // The outermost first, each with the place it is at.
        virtual std::vector<CallFrame> frames() const = 0;

        // How many calls there are above the script's own code.
        virtual int depth() const = 0;
    };
}

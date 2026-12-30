#pragma once
#include <cstddef>
#include <map>
#include <set>

namespace vm::bytecode
{
    class BytecodeProgram;

    // What the lambdas that a function creates do with its variables.
    struct LambdaCaptures
    {
        bool createsLambda = false;
        // A lambda assigns one of the variables: it can change while the
        // function waits for a call.
        bool assignsVariable = false;
        // Frame slots that lambdas read by reference: an assignment in the
        // function has to reach them.
        std::set<size_t> byReference;
        // The bodies of the lambdas, start and end. They lie in the code of
        // the function, which never runs into them.
        std::map<size_t, size_t> bodies;

        // At the start of a body: `ip` becomes its last instruction, for a
        // walk over the function's own code to go on behind it.
        bool skipBody(size_t& ip) const;
    };

    // Of the code in [start, end), which is a function or the script.
    LambdaCaptures lambdaCapturesOf(const BytecodeProgram& program, size_t start, size_t end);

    // Of the function (or the script) around the loop in [loopStart, loopEnd],
    // without the lambdas that are only created after the loop.
    LambdaCaptures lambdaCapturesInLoop(const BytecodeProgram& program, size_t loopStart, size_t loopEnd);
}

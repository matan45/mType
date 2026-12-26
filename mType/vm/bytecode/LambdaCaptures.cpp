#include "LambdaCaptures.hpp"

#include "BytecodeProgram.hpp"

namespace vm::bytecode
{
    namespace
    {
        void addLambda(LambdaCaptures& captures, const LambdaSite& site)
        {
            captures.createsLambda = true;
            if (site.hasBody()) captures.bodies.emplace(site.bodyStart, site.bodyEnd);
            // A lambda without its body may do anything.
            captures.assignsVariable = captures.assignsVariable || !site.hasBody() || !site.assigned.empty();
            captures.byReference.insert(site.byReference.begin(), site.byReference.end());
        }
    }

    bool LambdaCaptures::skipBody(size_t& ip) const
    {
        const auto body = bodies.find(ip);
        if (body == bodies.end()) return false;
        ip = body->second - 1;
        return true;
    }

    LambdaCaptures lambdaCapturesOf(const BytecodeProgram& program, size_t start, size_t end)
    {
        LambdaCaptures captures;
        for (const auto& site : program.lambdasOf(start, end).sites) addLambda(captures, site);
        return captures;
    }

    LambdaCaptures lambdaCapturesInLoop(const BytecodeProgram& program, size_t loopStart, size_t loopEnd)
    {
        LambdaCaptures captures;
        const auto* function = program.functionAround(loopStart);
        const auto& lambdas = function
            ? program.lambdasOf(function->startOffset, function->startOffset + function->instructionCount)
            : program.lambdasOf(0, program.getInstructionCount());

        size_t lastWayBack = loopEnd;  // the last jump to the loop from behind it
        for (const auto& [from, to] : lambdas.jumpsBack)
        {
            if (from > lastWayBack && to <= loopStart) lastWayBack = from;
        }
        for (const auto& site : lambdas.sites)
        {
            if (site.offset < lastWayBack) addLambda(captures, site);
        }
        return captures;
    }
}

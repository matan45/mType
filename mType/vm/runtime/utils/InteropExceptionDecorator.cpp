#include "InteropExceptionDecorator.hpp"
#include <cstddef>
#include <iterator>
#include "../../../errors/ScriptException.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include <sstream>

namespace vm::runtime::utils
{
    void decorateFromCallStack(errors::ScriptException& e,
                               const std::vector<CallFrame>& callStack,
                               const vm::bytecode::BytecodeProgram* program,
                               const std::vector<const vm::bytecode::BytecodeProgram*>& loadedPrograms)
    {
        if (callStack.empty() || program == nullptr) {
            return;
        }
        const auto programOf = [&](const CallFrame& frame) {
            const auto* own = frame.programIndex < loadedPrograms.size() ? loadedPrograms[frame.programIndex] : nullptr;
            return own ? own : program;
        };

        // 1. Update the exception's SourceLocation from the innermost frame.
        //    ExceptionExecutor uses (returnAddress - 1) because returnAddress
        //    is the resume point *after* the call. Mirror that exactly.
        const auto& innermost = callStack.back();
        size_t callSite = innermost.returnAddress > 0
                              ? innermost.returnAddress - 1
                              : innermost.returnAddress;

        const auto* calledFrom = callStack.size() > 1 ? programOf(callStack[callStack.size() - 2]) : program;
        if (auto* loc = calledFrom->getSourceLocation(callSite)) {
            errors::SourceLocation converted(loc->filename, loc->line, loc->column);
            e.setLocation(converted);
        }

        // 2. Format every frame as one trace line. Innermost-first iteration
        //    matches ExceptionExecutor::handleThrow character-for-character so
        //    the renderer's output is consistent across exception types.
        std::vector<std::string> trace;
        trace.reserve(callStack.size());
        for (auto it = callStack.rbegin(); it != callStack.rend(); ++it) {
            const auto& frame = *it;
            size_t site = frame.returnAddress > 0
                              ? frame.returnAddress - 1
                              : frame.returnAddress;
            const std::string& frameNameStr = programOf(frame)->getFrameName(frame.functionName);
            const auto caller = std::next(it);
            const auto* callerProgram = caller != callStack.rend() ? programOf(*caller) : program;
            std::ostringstream line;
            if (auto* frameLoc = callerProgram->getSourceLocation(site)) {
                line << "  at " << frameNameStr << " ("
                     << frameLoc->filename << ":"
                     << frameLoc->line << ":"
                     << frameLoc->column << ")";
            } else {
                line << "  at " << frameNameStr
                     << " (bytecode offset " << frame.returnAddress << ")";
            }
            trace.push_back(line.str());
        }
        e.setStackTrace(std::move(trace));
    }
}

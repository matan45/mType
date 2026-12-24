#include "FrameTrace.hpp"

#include <sstream>
#include <utility>

#include "../VirtualMachine.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../errors/ScriptException.hpp"
#include "../../../errors/UserException.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        // A diagnostic shows this many calls; a runaway recursion has a
        // thousand. An exception's `stackTrace` field keeps all of them.
        constexpr std::size_t MAX_REPORTED_CALLS = 20;

        constexpr const char* TRACE_FIELD = "stackTrace";

        // Where `call` is.
        std::optional<errors::SourceLocation> placeOf(const RunningCall& call)
        {
            const auto* location = call.program ? call.program->getSourceLocation(call.instruction) : nullptr;
            if (!location) return std::nullopt;
            return errors::SourceLocation(location->filename, location->line, location->column);
        }

        void shorten(std::vector<std::string>& lines)
        {
            if (lines.size() <= MAX_REPORTED_CALLS) return;
            // The innermost ones and the outermost one.
            const std::size_t left = lines.size() - MAX_REPORTED_CALLS;
            lines.erase(lines.begin() + MAX_REPORTED_CALLS - 1, lines.end() - 1);
            lines.insert(lines.end() - 1, "  ... " + std::to_string(left) + " more");
        }

        // The object a script exception carries; null for another value.
        runtimeTypes::klass::ObjectInstance* thrownObject(const errors::UserException& thrown)
        {
            const auto& value = thrown.getExceptionValue();
            return value::isObject(value) ? value::asObject(value).get() : nullptr;
        }
    }

    FrameTrace::FrameTrace(const VirtualMachine& vm)
        : vm(vm)
    {
    }

    const std::vector<RunningCall>& FrameTrace::running() const
    {
        if (!calling) calling = runningCalls(vm);
        return *calling;
    }

    std::optional<errors::SourceLocation> FrameTrace::place() const
    {
        return running().empty() ? std::nullopt : placeOf(running().back());
    }

    std::string FrameTrace::line(std::size_t call) const
    {
        const RunningCall& callee = running()[call];
        const std::string start = "  at " + *callee.function + " (";
        if (call == 0)
        {
            // Nothing in the script called it: the script itself, or a
            // function the host started.
            const std::string& file = callee.program->getSourceFilePath();
            const bool isScript = *callee.function == "__script_main__" && !file.empty();
            return start + (isScript ? file : "native code") + ")";
        }
        if (callee.startedNatively) return start + "native code)";
        const RunningCall& caller = running()[call - 1];
        if (const auto from = placeOf(caller)) return start + from->toString() + ")";
        return start + "bytecode offset " + std::to_string(caller.instruction) + ")";
    }

    std::vector<std::string> FrameTrace::calls() const
    {
        std::vector<std::string> lines;
        lines.reserve(running().size());
        for (std::size_t call = running().size(); call > 0; --call)
        {
            lines.push_back(line(call - 1));
        }
        return lines;
    }

    std::string FrameTrace::text(const errors::SourceLocation& at) const
    {
        std::string trace = "  at " + (at.isKnown() ? at.toString() : "<unknown location>") + "\n";
        for (const auto& line : calls())
        {
            trace += line + "\n";
        }
        return trace;
    }

    void FrameTrace::locate(errors::ScriptException& error) const
    {
        if (error.getLocation().isKnown()) return;
        if (const auto at = place()) error.setLocation(*at);
    }

    void FrameTrace::describe(errors::ScriptException& error) const
    {
        if (vm.getCallStack().empty()) return;
        locate(error);
        if (!error.getStackTrace().empty()) return;

        auto lines = calls();
        shorten(lines);
        error.setStackTrace(std::move(lines));
    }

    void FrameTrace::describe(errors::UserException& thrown) const
    {
        locate(thrown);
        auto* object = thrownObject(thrown);
        if (!object) return;
        const auto trace = object->getFieldValue(TRACE_FIELD);
        if (value::isAnyString(trace) && value::asStringView(trace).empty())
        {
            object->setField(TRACE_FIELD, text(thrown.getLocation()));
        }
    }

    void FrameTrace::reportUncaught(errors::UserException& thrown)
    {
        const auto* object = thrownObject(thrown);
        if (!object || !thrown.getStackTrace().empty()) return;
        const auto trace = object->getFieldValue(TRACE_FIELD);
        if (!value::isAnyString(trace)) return;

        std::istringstream text{std::string(value::asStringView(trace))};
        std::vector<std::string> lines;
        std::string line;
        // The place comes first; the diagnostic shows it, unless it is another
        // one (a script may write the field itself).
        const std::string shown = "  at " + thrown.getLocation().toString();
        while (std::getline(text, line))
        {
            if (!lines.empty() || line != shown) lines.push_back(line);
        }
        shorten(lines);
        if (const auto& awaited = thrown.getAwaitedAt()) lines.push_back("  awaited at " + awaited->toString());
        thrown.setStackTrace(std::move(lines));
    }
}

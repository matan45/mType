#include "FrameTrace.hpp"

#include <charconv>
#include <sstream>
#include <string_view>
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
        constexpr std::string_view PLACE_PREFIX = "  at ";

        // Takes ":<number>" off the end of `text`.
        std::optional<int> takeLastNumber(std::string_view& text)
        {
            const std::size_t colon = text.rfind(':');
            if (colon == std::string_view::npos) return std::nullopt;
            const char* const end = text.data() + text.size();
            int number = 0;
            const auto [stop, error] = std::from_chars(text.data() + colon + 1, end, number);
            if (error != std::errc() || stop != end) return std::nullopt;
            text = text.substr(0, colon);
            return number;
        }

        std::optional<errors::SourceLocation> placeOf(const bytecode::BytecodeProgram* program, std::size_t instruction)
        {
            const auto* location = program ? program->getSourceLocation(instruction) : nullptr;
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

        bool isKnown(const errors::SourceLocation& location)
        {
            return location.getFilename() != errors::SourceLocation().getFilename();
        }
    }

    FrameTrace::FrameTrace(const VirtualMachine& vm)
        : vm(vm), program(nullptr), instruction(0)
    {
        const auto now = vm.captureNestedEntry();
        program = now.executionProgram;
        instruction = now.ip;
    }

    FrameTrace::FrameTrace(const VirtualMachine& vm, const bytecode::BytecodeProgram* program, std::size_t instruction)
        : vm(vm), program(program), instruction(instruction)
    {
    }

    std::optional<errors::SourceLocation> FrameTrace::place() const
    {
        return placeOf(program, instruction);
    }

    std::string FrameTrace::call(std::size_t frame) const
    {
        const auto& stack = vm.getCallStack();
        const std::string line = "  at " + vm.frameName(stack[frame]) + " (";
        if (frame == 0)
        {
            // Nothing in the script called it: the script itself, or a
            // function the host started.
            const std::string& file = vm.programForFrame(stack[frame])->getSourceFilePath();
            const bool isScript = vm.frameName(stack[frame]) == "__script_main__" && !file.empty();
            return line + (isScript ? file : "native code") + ")";
        }
        // A frame's returnAddress is the call instruction itself.
        const auto* caller = vm.programForFrame(stack[frame - 1]);
        const std::size_t callSite = stack[frame].returnAddress;
        if (const auto from = placeOf(caller, callSite)) return line + from->toString() + ")";
        // Past the end of the program: the event loop resumes the body.
        if (callSite >= caller->getInstructionCount()) return line + "native code)";
        return line + "bytecode offset " + std::to_string(callSite) + ")";
    }

    std::vector<std::string> FrameTrace::calls() const
    {
        std::vector<std::string> lines;
        const std::size_t count = vm.getCallStack().size();
        lines.reserve(count);
        for (std::size_t frame = count; frame > 0; --frame)
        {
            lines.push_back(call(frame - 1));
        }
        return lines;
    }

    std::string FrameTrace::text(const errors::SourceLocation& at) const
    {
        std::string trace = "  at " + (isKnown(at) ? at.toString() : "<unknown location>") + "\n";
        for (const auto& line : calls())
        {
            trace += line + "\n";
        }
        return trace;
    }

    std::optional<errors::SourceLocation> FrameTrace::thrownAt(const value::Value& exception)
    {
        if (!value::isObject(exception)) return std::nullopt;
        const auto trace = value::asObject(exception)->getFieldValue(TRACE_FIELD);
        if (!value::isAnyString(trace)) return std::nullopt;

        // "  at <file>:<line>:<column>"; a file name may have colons too.
        std::string_view line = value::asStringView(trace);
        line = line.substr(0, line.find('\n'));
        if (!line.starts_with(PLACE_PREFIX)) return std::nullopt;
        line.remove_prefix(PLACE_PREFIX.size());
        const auto column = takeLastNumber(line);
        const auto lineNumber = takeLastNumber(line);
        if (!column || !lineNumber) return std::nullopt;
        return errors::SourceLocation(std::string(line), *lineNumber, *column);
    }

    void FrameTrace::describe(errors::ScriptException& error) const
    {
        if (vm.getCallStack().empty()) return;
        if (const auto at = place()) error.setLocation(*at);  // only when it has none
        if (!error.getStackTrace().empty()) return;

        auto lines = calls();
        shorten(lines);
        error.setStackTrace(std::move(lines));
    }

    void FrameTrace::describe(errors::UserException& thrown) const
    {
        if (const auto at = place()) thrown.setLocation(*at);  // only when it has none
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
        // The place comes first; the diagnostic shows it, unless the exception
        // was raised again elsewhere (by the `await` of a rejected promise).
        const std::string shown = "  at " + thrown.getLocation().toString();
        while (std::getline(text, line))
        {
            if (!lines.empty() || line != shown) lines.push_back(line);
        }
        shorten(lines);
        thrown.setStackTrace(std::move(lines));
    }
}

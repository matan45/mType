#include "FrameTrace.hpp"

#include <charconv>
#include <sstream>
#include <string_view>
#include <unordered_set>
#include <utility>

#include "../VirtualMachine.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../constants/ExceptionConstants.hpp"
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
        constexpr std::size_t MAX_REPORTED_CAUSES = 20;

        constexpr const char* TRACE_FIELD = "stackTrace";
        constexpr const char* CAUSE_FIELD = "cause";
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

        // The exceptions that led to `exception`, the nearest first. When they
        // go round in a circle, the last one is `exception` or in the chain
        // for the second time.
        struct Causes
        {
            std::vector<value::Value> chain;
            bool isCircle = false;
        };

        Causes causesOf(const value::Value& exception)
        {
            Causes causes;
            std::unordered_set<const void*> seen{value::asObject(exception).get()};
            value::Value next = value::asObject(exception)->getFieldValue(CAUSE_FIELD);
            // A class may have a field of its own with that name.
            while (!causes.isCircle && value::isObject(next) && value::asObject(next) &&
                   value::asObject(next)->isInstanceOf(constants::exception::BASE_EXCEPTION_CLASS))
            {
                causes.isCircle = !seen.insert(value::asObject(next).get()).second;
                causes.chain.push_back(next);
                next = value::asObject(causes.chain.back())->getFieldValue(CAUSE_FIELD);
            }
            return causes;
        }

        std::string causeLine(const value::Value& cause)
        {
            const std::string message = errors::UserException::messageOf(cause);
            return "  caused by " + value::asObject(cause)->getTypeName() + (message.empty() ? "" : ": " + message);
        }

        void addCauses(const value::Value& exception, std::vector<std::string>& lines)
        {
            const auto [chain, isCircle] = causesOf(exception);
            // The nearest ones and the one it began with.
            const std::size_t left = chain.size() > MAX_REPORTED_CAUSES ? chain.size() - MAX_REPORTED_CAUSES : 0;
            for (std::size_t i = 0; i < chain.size(); ++i)
            {
                if (left > 0 && i == MAX_REPORTED_CAUSES - 1)
                {
                    lines.push_back("  ... " + std::to_string(left) + " more");
                    i += left;
                }
                const auto at = FrameTrace::thrownAt(chain[i]);
                const bool isAgain = isCircle && i + 1 == chain.size();
                lines.push_back(causeLine(chain[i]) +
                                (isAgain ? " (again)" : at ? " (thrown at " + at->toString() + ")" : ""));
            }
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
            if (callee.madeAt) return start + callee.madeAt->toString() + ")";
            // Nothing in the script called it: the script itself, or a
            // function the host started.
            const std::string& file = callee.program->getSourceFilePath();
            const bool isScript = *callee.function == SCRIPT_FUNCTION && !file.empty();
            return start + (isScript ? file : "native code") + ")";
        }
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

    void FrameTrace::reportUncaught(errors::UserException& thrown, const std::string& remark)
    {
        if (!thrown.getStackTrace().empty()) return;
        const auto* object = thrownObject(thrown);
        const auto trace = object ? object->getFieldValue(TRACE_FIELD) : value::Value();

        std::istringstream text{value::isAnyString(trace) ? std::string(value::asStringView(trace)) : std::string()};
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
        if (!remark.empty()) lines.push_back(remark);
        if (object) addCauses(thrown.getExceptionValue(), lines);
        thrown.setStackTrace(std::move(lines));
    }
}

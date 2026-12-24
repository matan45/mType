#pragma once

#include <exception>
#include <optional>
#include <utility>
#include "FrameTrace.hpp"
#include "../VirtualMachine.hpp"
#include "../../../errors/ScriptException.hpp"
#include "../../../errors/UserException.hpp"

namespace vm::runtime::utils
{
    /**
     * @brief MYT-549: the exception boundary every interop entry point shares
     *
     * invokeMethod, invokeStaticMethod, createObject and invokeResolved run
     * `body(entry, escaped)` inside it. `entry` is what the call puts back
     * (MYT-643: the call stack's depth, not a copy of it); `escaped` is where
     * the nested loop hands back a user exception it could not handle.
     *
     * - A user exception is not decorated: the throw recorded its own trace,
     *   and the frames below the boundary (the caller's) are still there. One
     *   that leaves the script altogether is a host's to report (MYT-743).
     * - Any other script exception (a name lookup that failed, an engine
     *   error) gets the live call stack's location and trace before the
     *   state is restored (MYT-46). Lookups therefore run inside the body.
     * - The exception is rethrown after the catch blocks, never inside one
     *   (MYT-642, see NativeStack.hpp), once the entry state is restored.
     */
    template <class Body>
    value::Value runInteropCall(VirtualMachine& vm, Body&& body)
    {
        const VirtualMachine::NestedEntry entry = vm.captureNestedEntry();
        std::optional<std::exception_ptr> escaped;
        try
        {
            return std::forward<Body>(body)(entry, escaped);
        }
        catch (errors::UserException& e)
        {
            if (entry.depth == 0) FrameTrace::reportUncaught(e);
            escaped.emplace(std::current_exception());
        }
        catch (errors::ScriptException& e)
        {
            FrameTrace(vm).describe(e);
            escaped.emplace(std::current_exception());
        }
        catch (...)
        {
            escaped.emplace(std::current_exception());
        }
        vm.restoreNestedEntry(entry);
        std::rethrow_exception(std::move(*escaped));
    }
}

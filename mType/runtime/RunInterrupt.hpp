#pragma once
#include <atomic>
#include <string>
#include "../errors/ScriptException.hpp"

namespace runtime
{
    // Thrown into the code that runs once a stop was requested. Not a
    // UserException: no catch of a script takes it.
    class RunInterrupted : public errors::ScriptException
    {
    public:
        // The place is filled in where the exception leaves the script code.
        RunInterrupted() : ScriptException("the run was stopped from outside", errors::SourceLocation()) {}
    };

    // Another thread asks whatever script code runs in this process to stop:
    // the time limit of a test, a host's stop button. The interpreter and
    // compiled loops look every GC_CHECK_INTERVAL steps, the event loop once a
    // turn. The request stays until clear(), so a body that turns the
    // exception into a rejection does not go on.
    class RunInterrupt
    {
    public:
        static void request() noexcept { flag.store(true, std::memory_order_relaxed); }
        static void clear() noexcept { flag.store(false, std::memory_order_relaxed); }
        static bool requested() noexcept { return flag.load(std::memory_order_relaxed); }

        // Whether somebody may ask. A request does not wake an idle event loop,
        // so the loop looks from time to time, but only while it is expected.
        static void expect() noexcept { ++waiting; }
        static void expectNoMore() noexcept { --waiting; }
        static bool expected() noexcept { return waiting.load(std::memory_order_relaxed) > 0; }

    private:
        inline static std::atomic<bool> flag{false};
        inline static std::atomic<int> waiting{0};
    };
}

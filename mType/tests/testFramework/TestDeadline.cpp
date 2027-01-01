#include "TestDeadline.hpp"
#include <cstdio>
#include <cstdlib>
#include <utility>
#include "../../runtime/RunInterrupt.hpp"

namespace tests::testFramework
{
    std::chrono::milliseconds TestDeadline::limitOf(TestType type)
    {
        switch (type)
        {
            case TestType::NATIVE_CALLBACK:
            case TestType::EXE_TEST:
            case TestType::EXE_GUI_TEST:
                return kLongLimit;
            default:
                return kScriptLimit;
        }
    }

    TestDeadline::TestDeadline(std::string name, std::chrono::milliseconds limit)
        : testName(std::move(name))
    {
        ::runtime::RunInterrupt::clear();
        ::runtime::RunInterrupt::expect();
        watcher = std::thread([this, limit] { watch(limit); });
    }

    TestDeadline::~TestDeadline() { end(); }

    void TestDeadline::watch(std::chrono::milliseconds limit)
    {
        std::unique_lock<std::mutex> lock(mutex);
        if (changed.wait_for(lock, limit, [this] { return over; })) return;
        expired = true;
        ::runtime::RunInterrupt::request();
        if (changed.wait_for(lock, kGrace, [this] { return over; })) return;
        // stdio, because std::cout is redirected while a test runs.
        std::fprintf(stderr, "\nThe test '%s' did not end within %lld ms and could not be stopped.\n",
                     testName.c_str(), static_cast<long long>(limit.count()));
        std::fflush(stderr);
        std::_Exit(kExitCode);
    }

    bool TestDeadline::end()
    {
        {
            std::lock_guard<std::mutex> lock(mutex);
            over = true;
        }
        changed.notify_all();
        if (watcher.joinable())
        {
            watcher.join();
            ::runtime::RunInterrupt::expectNoMore();
            ::runtime::RunInterrupt::clear();
        }
        return expired;
    }
}

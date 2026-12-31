#pragma once
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include "TestTypeEnum.hpp"

namespace tests::testFramework
{
    // Stops a test that runs longer than its limit (MYT-683). At the limit the
    // script code is interrupted, and the test fails. Code that does not look
    // at the interrupt (a native call that blocks) gets kGrace more; then the
    // process ends with the test's name, since a thread cannot be stopped.
    //
    // The limits are there to name a test that hangs, not to measure: a busy
    // machine runs tests that start processes up to 18 times slower.
    class TestDeadline
    {
    public:
        static constexpr std::chrono::milliseconds kScriptLimit{30000};
        // C++ tests and tests of executables compile programs and start
        // processes, and nothing can stop them half way.
        static constexpr std::chrono::milliseconds kLongLimit{300000};
        static constexpr std::chrono::milliseconds kGrace{60000};
        static constexpr int kExitCode = 124;

        static std::chrono::milliseconds limitOf(TestType type);

        TestDeadline(std::string testName, std::chrono::milliseconds limit);
        ~TestDeadline();
        TestDeadline(const TestDeadline&) = delete;
        TestDeadline& operator=(const TestDeadline&) = delete;

        // The test is over. True when it had passed its limit.
        bool end();

    private:
        void watch(std::chrono::milliseconds limit);

        std::string testName;
        std::mutex mutex;
        std::condition_variable changed;
        bool over = false;
        bool expired = false;
        std::thread watcher;
    };
}

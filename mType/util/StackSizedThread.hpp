#pragma once

#include <cstddef>
#include <functional>

#ifndef _WIN32
#include <pthread.h>
#endif

namespace util
{
    /**
     * A thread with a stack of a given size. std::thread takes what the
     * platform gives it: 1 MB on Windows, 8 MB on Linux, 512 KB on macOS. That
     * is too little for the deepest source the parser accepts on some of them.
     *
     * Joined on destruction unless detached. As with std::thread, an exception
     * that leaves `body` ends the process.
     */
    class StackSizedThread
    {
    public:
        StackSizedThread() = default;

        /** Throws std::system_error when the thread cannot be started. */
        StackSizedThread(std::size_t stackBytes, std::function<void()> body);
        ~StackSizedThread();

        StackSizedThread(StackSizedThread&& other) noexcept;
        StackSizedThread& operator=(StackSizedThread&& other) noexcept;
        StackSizedThread(const StackSizedThread&) = delete;
        StackSizedThread& operator=(const StackSizedThread&) = delete;

        /** Both do nothing for a thread already joined, detached or never started. */
        void join() noexcept;
        void detach() noexcept;

    private:
#ifdef _WIN32
        using Handle = void*;
#else
        using Handle = pthread_t;
#endif
        Handle handle{};
        bool running = false;
    };
}

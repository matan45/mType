#include "StackSizedThread.hpp"

#include <cerrno>
#include <memory>
#include <system_error>
#include <utility>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <process.h>
#endif

namespace util
{
    namespace
    {
        using Body = std::function<void()>;

        // Takes the body over from the starting thread. What it captured is
        // released before the thread ends, so join() waits for that too.
        void runBody(void* argument) noexcept
        {
            const std::unique_ptr<Body> body(static_cast<Body*>(argument));
            (*body)();
        }

#ifdef _WIN32
        unsigned __stdcall threadMain(void* argument)
        {
            runBody(argument);
            return 0;
        }
#else
        void* threadMain(void* argument)
        {
            runBody(argument);
            return nullptr;
        }

        int startThread(pthread_t& handle, std::size_t stackBytes, void* argument)
        {
            pthread_attr_t attributes;
            int failed = pthread_attr_init(&attributes);
            if (failed != 0) return failed;
            failed = pthread_attr_setstacksize(&attributes, stackBytes);
            if (failed == 0) failed = pthread_create(&handle, &attributes, threadMain, argument);
            pthread_attr_destroy(&attributes);
            return failed;
        }
#endif
    }

    StackSizedThread::StackSizedThread(std::size_t stackBytes, std::function<void()> body)
    {
        auto owned = std::make_unique<Body>(std::move(body));
#ifdef _WIN32
        // Without the flag the size is the stack's initial commit, and the
        // reservation stays the executable's default.
        handle = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, static_cast<unsigned>(stackBytes), threadMain,
                                                         owned.get(), STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr));
        const int failed = handle == nullptr ? errno : 0;
#else
        const int failed = startThread(handle, stackBytes, owned.get());
#endif
        if (failed != 0)
        {
            throw std::system_error(failed, std::generic_category(), "could not start a thread");
        }
        owned.release();
        running = true;
    }

    StackSizedThread::~StackSizedThread()
    {
        join();
    }

    StackSizedThread::StackSizedThread(StackSizedThread&& other) noexcept
        : handle(other.handle), running(std::exchange(other.running, false))
    {
    }

    StackSizedThread& StackSizedThread::operator=(StackSizedThread&& other) noexcept
    {
        if (this != &other)
        {
            join();
            handle = other.handle;
            running = std::exchange(other.running, false);
        }
        return *this;
    }

    void StackSizedThread::join() noexcept
    {
        if (!std::exchange(running, false)) return;
#ifdef _WIN32
        WaitForSingleObject(handle, INFINITE);
        CloseHandle(handle);
#else
        pthread_join(handle, nullptr);
#endif
    }

    void StackSizedThread::detach() noexcept
    {
        if (!std::exchange(running, false)) return;
#ifdef _WIN32
        CloseHandle(handle);
#else
        pthread_detach(handle);
#endif
    }
}

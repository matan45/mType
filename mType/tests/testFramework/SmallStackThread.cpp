#include "SmallStackThread.hpp"
#include <exception>
#include <stdexcept>
#include <string>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <process.h>
#else
#include <pthread.h>
#endif

namespace tests::testFramework
{
    namespace
    {
        struct ThreadRun
        {
            const std::function<void()>* body;
            std::exception_ptr failure;
        };

        void runBody(void* argument) noexcept
        {
            auto* run = static_cast<ThreadRun*>(argument);
            try
            {
                (*run->body)();
            }
            catch (...)
            {
                run->failure = std::current_exception();
            }
        }

#if defined(_WIN32)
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
#endif

        [[noreturn]] void failToStart(std::size_t stackBytes)
        {
            throw std::runtime_error("could not start a thread with a " + std::to_string(stackBytes) +
                                     " byte stack");
        }
    }

    void runOnThreadWithStack(std::size_t stackBytes, const std::function<void()>& body)
    {
        ThreadRun run{&body, nullptr};
#if defined(_WIN32)
        // Without the flag the size is the stack's initial commit, and the
        // reservation stays the executable's default.
        const uintptr_t thread = _beginthreadex(nullptr, static_cast<unsigned>(stackBytes), threadMain, &run,
                                                STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
        if (thread == 0)
        {
            failToStart(stackBytes);
        }
        WaitForSingleObject(reinterpret_cast<HANDLE>(thread), INFINITE);
        CloseHandle(reinterpret_cast<HANDLE>(thread));
#else
        pthread_attr_t attributes;
        pthread_attr_init(&attributes);
        int failed = pthread_attr_setstacksize(&attributes, stackBytes);
        pthread_t thread{};
        if (failed == 0)
        {
            failed = pthread_create(&thread, &attributes, threadMain, &run);
        }
        pthread_attr_destroy(&attributes);
        if (failed != 0)
        {
            failToStart(stackBytes);
        }
        pthread_join(thread, nullptr);
#endif
        if (run.failure)
        {
            std::rethrow_exception(run.failure);
        }
    }
}

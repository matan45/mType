#include "NativeStack.hpp"
#include <algorithm>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__) || defined(__linux__)
#include <pthread.h>
#endif

namespace vm::runtime::utils::nativeStack
{
    namespace
    {
        // Kept free below limit(): the guard pages, and room for the
        // system's own overflow handling.
        constexpr std::uintptr_t kGuardBytes = 32 * 1024;

        // The current thread's stack: [low, high). False when the platform
        // does not say.
        bool stackRange(std::uintptr_t& low, std::uintptr_t& high) noexcept
        {
#if defined(_WIN32)
            ULONG_PTR lowLimit = 0;
            ULONG_PTR highLimit = 0;
            GetCurrentThreadStackLimits(&lowLimit, &highLimit);
            low = static_cast<std::uintptr_t>(lowLimit);
            high = static_cast<std::uintptr_t>(highLimit);
            return low != 0;
#elif defined(__APPLE__)
            pthread_t self = pthread_self();
            high = reinterpret_cast<std::uintptr_t>(pthread_get_stackaddr_np(self));
            const std::size_t size = pthread_get_stacksize_np(self);
            low = high > size ? high - size : 0;
            return low != 0;
#elif defined(__linux__)
            pthread_attr_t attr;
            if (pthread_getattr_np(pthread_self(), &attr) != 0)
            {
                return false;
            }
            void* base = nullptr;
            std::size_t size = 0;
            const int rc = pthread_attr_getstack(&attr, &base, &size);
            pthread_attr_destroy(&attr);
            low = reinterpret_cast<std::uintptr_t>(base);
            high = low + size;
            return rc == 0 && base != nullptr;
#else
            low = 0;
            high = 0;
            return false;
#endif
        }
    }

    namespace detail
    {
        std::uintptr_t computeLimit() noexcept
        {
            std::uintptr_t low = 0;
            std::uintptr_t high = 0;
            return stackRange(low, high) ? low + kGuardBytes : 0;
        }

        std::size_t computeInteropHeadroom() noexcept
        {
            std::uintptr_t low = 0;
            std::uintptr_t high = 0;
            if (!stackRange(low, high) || high <= low + kGuardBytes)
            {
                return kInteropHeadroom;  // unknown: remaining() is unlimited anyway
            }
            const std::size_t usable = static_cast<std::size_t>(high - low - kGuardBytes);
            return std::min(kInteropHeadroom, usable / 4);
        }
    }
}

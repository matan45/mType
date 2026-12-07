#include "NativeStack.hpp"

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
    }

    namespace detail
    {
        std::uintptr_t computeLimit() noexcept
        {
#if defined(_WIN32)
            ULONG_PTR low = 0;
            ULONG_PTR high = 0;
            GetCurrentThreadStackLimits(&low, &high);
            return low != 0 ? static_cast<std::uintptr_t>(low) + kGuardBytes : 0;
#elif defined(__APPLE__)
            pthread_t self = pthread_self();
            const auto top = reinterpret_cast<std::uintptr_t>(pthread_get_stackaddr_np(self));
            const std::size_t size = pthread_get_stacksize_np(self);
            return top > size ? top - size + kGuardBytes : 0;
#elif defined(__linux__)
            pthread_attr_t attr;
            if (pthread_getattr_np(pthread_self(), &attr) != 0)
            {
                return 0;
            }
            void* base = nullptr;
            std::size_t size = 0;
            const int rc = pthread_attr_getstack(&attr, &base, &size);
            pthread_attr_destroy(&attr);
            return rc == 0 && base != nullptr ? reinterpret_cast<std::uintptr_t>(base) + kGuardBytes : 0;
#else
            return 0;
#endif
        }
    }
}

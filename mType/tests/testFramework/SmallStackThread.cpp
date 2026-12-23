#include "SmallStackThread.hpp"
#include "../../util/StackSizedThread.hpp"
#include <exception>

namespace tests::testFramework
{
    void runOnThreadWithStack(std::size_t stackBytes, const std::function<void()>& body)
    {
        std::exception_ptr failure;
        util::StackSizedThread(stackBytes, [&body, &failure] {
            try
            {
                body();
            }
            catch (...)
            {
                failure = std::current_exception();
            }
        }).join();
        if (failure)
        {
            std::rethrow_exception(failure);
        }
    }
}

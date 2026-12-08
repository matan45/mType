#pragma once
#include <cstddef>
#include <functional>

namespace tests::testFramework
{
    /**
     * Runs `body` on a new thread whose stack is `stackBytes` and waits for
     * it. An exception `body` throws is rethrown on the calling thread.
     *
     * For tests of what happens when the native stack runs out (MYT-642).
     * The stack the harness's own thread has differs by platform (1 MB on
     * Windows, 8 MB elsewhere) and its frames by build configuration, so a
     * recursion depth fixed in a fixture is too shallow somewhere and far too
     * slow somewhere else. With a stack of a known size the test finds the
     * depth itself.
     *
     * The calling thread only waits, so `body` may drive an interpreter the
     * calling thread created: one thread uses it at a time.
     */
    void runOnThreadWithStack(std::size_t stackBytes, const std::function<void()>& body);
}

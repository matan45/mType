#include "ControlFlowTestSuite.hpp"
#include <string>

// MYT-738: wrong results of compiled code, and the loop and function shapes the
// JIT used to refuse because of them.
namespace tests::testSuite
{
    using namespace testFramework;

    void ControlFlowTestSuite::addCompiledCodeTests()
    {
        addOutputVerificationTest("MYT-738 Float Object Comparisons In Compiled Code",
                                  passPath + "jitFloatBoxComparisons.mt");
    }
}

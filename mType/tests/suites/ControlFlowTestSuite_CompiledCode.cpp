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
        addOutputVerificationTest("MYT-738 Compiled For-Each Over A Subclass Of ArrayList",
                                  passPath + "jitForEachSubclassOfArrayList.mt");
        addOutputVerificationTest("MYT-738 Static Fields In Inlined Callees",
                                  passPath + "jitStaticFieldInInlinedCallee.mt");
        addOutputVerificationTest("MYT-738 Boxed Ints And Bools As Indexes, Sizes And Conditions",
                                  passPath + "jitBoxedValueAsRawOperand.mt");
        addOutputVerificationTest("MYT-738 Array Length After A Loop Reassigns The Array",
                                  passPath + "jitArrayLengthAfterReassign.mt");
        addOutputVerificationTest("MYT-738 Compiled Loop With A Chain Of Conditions",
                                  passPath + "jitShapeOrChainInLoop.mt");
        addOutputVerificationTest("MYT-738 Compiled Loop With Several Returns Of Objects",
                                  passPath + "jitEarlyBoxedReturns.mt");
        addOutputVerificationTest("MYT-738 Compiled Loop After A Dead Store Of An Index",
                                  passPath + "jitShapeDeadStoreIndex.mt");
        addOutputVerificationTest("MYT-738 Compiled Loops Over A Global Array",
                                  passPath + "jitShapeGlobalArrayInLoop.mt");
        addOutputVerificationTest("MYT-738 Compiled Loop With Calls In A Branch",
                                  passPath + "jitShapeCallsInBranch.mt");
        addOutputVerificationTest("MYT-738 Throw Out Of A Compiled Loop",
                                  passPath + "jitThrowFromCompiledLoop.mt");
        addOutputVerificationTest("MYT-738 Return Out Of A Compiled Loop Of An Async Function",
                                  passPath + "jitReturnFromAsyncLoop.mt");
        addOutputVerificationTest("MYT-738 Static Fields In Compiled Code",
                                  passPath + "jitStaticFields.mt");
    }
}

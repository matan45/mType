#pragma once

#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    /**
     * MYT-42 — first suite in the project that asserts on value::Value
     * results directly from C++ via ScriptAPI. Every test is a
     * NATIVE_CALLBACK — no .mt file is driven through stdout+.expected.
     *
     * The callbacks exercise the new FFI surface (getClass,
     * getGenericArguments, classOf, isInstanceOf) plus the hygiene
     * contract that ObjectInstance must never need to be unwrapped in
     * native user code.
     */
    class ScriptApiNativeTestSuite : public testFramework::TestSuite
    {
    public:
        explicit ScriptApiNativeTestSuite()
            : TestSuite("ScriptAPI Native Test Suite") {}
        void setupTests() override;

    private:
        // MYT-642 (ScriptApiNativeTestSuite_NativeStack.cpp).
        void setupNativeStackTests();
        // MYT-643 (ScriptApiNativeTestSuite_NestedUnwind.cpp).
        void setupNestedUnwindTests();
        // MYT-647 (ScriptApiNativeTestSuite_AsyncLambda.cpp).
        void setupAsyncLambdaTests();
        // ScriptApiNativeTestSuite_Rebuild.cpp
        void setupRebuildTests();
        // MYT-750 (ScriptApiNativeTestSuite_CallNames.cpp).
        void setupCallNameTests();
        // MYT-699 (ScriptApiNativeTestSuite_BlockOn.cpp).
        void setupBlockOnTests();
    };
}

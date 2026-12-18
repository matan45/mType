#include "ReflectionTestSuite.hpp"
#include <filesystem>
#include <memory>
#include <string>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/ParityRun.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/NativeArray.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-548: the reflection parity suite. reflection/parity/ReflectionDumper.mt
// prints the reflective surface of the corpus (reflection/parity/corpus);
// the dump from source must equal, byte for byte, the dump from a .mtc and
// from a consumer of the corpus built as a .mtcLib whose sources were
// removed. Each runs in the tier of the test (the suite runs twice).
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        // reflectionDump.mt runs "ReflectionDumper.mt" over "corpus/src/ReflectionCorpus.mt".
        const std::string kParity = "mType/tests/testFiles/reflection/parity/";
        const std::string kDump = kParity + "reflectionDump.mt";

        void checkSourceVsMtc(services::ScriptInterpreter& interp)
        {
            const bool jit = interp.getVM()->isJitEnabled();
            requireIdentical("The .mtc dump", runScriptCaptured(kDump, jit), runMtcCaptured(kDump, jit));
        }

        void checkSourceVsMtcLib(services::ScriptInterpreter& interp)
        {
            const std::string source = runScriptCaptured(kDump, interp.getVM()->isJitEnabled());
            RemoveOnExit cleanup;
            const fs::path consumerRoot = kParity + "consumer";
            const fs::path library =
                installLibraryWithoutSources(kParity + "corpus/ReflectionCorpus.mtproj", consumerRoot, cleanup);
            value::Value args = std::make_shared<value::NativeArray>(0, value::ValueType::STRING);
            const std::string fromLibrary = runConsumerInProcess(
                interp, (consumerRoot / "ReflectionParityConsumer.mtproj").string(), library, "App", "main", {args});
            requireIdentical("The .mtcLib dump", source, fromLibrary);
        }
    }

    void ReflectionTestSuite::setupMyt548Tests()
    {
        // === MYT-548: the dump itself (a reviewable golden file) ===
        addOutputVerificationTest("MYT-548 parity: source", kDump);

        // === MYT-548: the same dump from every load path ===
        addInterpreterCallbackTest("MYT-548 parity: source vs .mtc", "", checkSourceVsMtc);
        addInterpreterCallbackTest("MYT-548 parity: source vs .mtcLib", "", checkSourceVsMtcLib);

        // === MYT-548: canary (interface method facts are not reflected yet, MYT-651) ===
        // Not a load-path divergence today (source reports them neither), but
        // the format does not record them: when reflection reports them, a
        // .mtc must give the same answers.
        constexpr bool kInterfaceMethodFactsFixed = false;
        const std::string interfaceFacts = kParity + "interfaceMethodFacts.mt";
        if (kInterfaceMethodFactsFixed)
        {
            addOutputVerificationTest("MYT-548 interface method facts (source)", interfaceFacts);
            addMtcRoundTripTest("MYT-548 interface method facts (.mtc)", interfaceFacts);
        }
        else
        {
            addSkippedTest("MYT-548 interface method facts",
                           "canary, fails today: an async interface method answers isAsync() false and its "
                           "parameters' annotations are not listed, even from source; format v19 records "
                           "neither (MYT-651). Fixture: " + interfaceFacts);
        }
    }
}

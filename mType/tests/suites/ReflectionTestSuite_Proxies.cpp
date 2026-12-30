#include "ReflectionTestSuite.hpp"

// MYT-561 (experimental): interface proxies. ProxySynthesisPass generates the
// class "$Proxy$<I>" of a @Proxyable interface at compile time; each of its
// methods passes the call to an InvocationHandler (reflect/Proxy.mt). The pass
// tests run with and without the JIT; the hot loop also runs from .mtc. The
// spike's findings are in docs/spikes/MYT-561-interface-proxies.md.
namespace tests::testSuite
{
    using namespace testFramework;

    void ReflectionTestSuite::setupMyt561Tests()
    {
        // === MYT-561: GENERATED PROXY CLASSES ===
        addOutputVerificationTest("MYT-561 Proxy Forwards Every Call", passPath + "proxyForwarding.mt");
        addOutputVerificationTest("MYT-561 Proxy Matches The Hand-Written Class",
                                  passPath + "proxyMatchesHandWritten.mt");
        addOutputVerificationTest("MYT-561 Proxy Delegates With Method.invoke", passPath + "proxyDelegate.mt");
        addOutputVerificationTest("MYT-561 Proxy Value Class Argument", passPath + "proxyValueClassArg.mt");
        addOutputVerificationTest("MYT-561 Proxy Forwards Inherited Methods", passPath + "proxyExtendsInterface.mt");
        addOutputVerificationTest("MYT-561 Proxy Hot Loop Parity", passPath + "proxyHotLoop.mt");
        addOutputVerificationTest("MYT-561 Proxy Class Hidden From Discovery",
                                  passPath + "proxyHiddenFromDiscovery.mt");
        addMtcRoundTripTest("MYT-561 Proxy Forwards Every Call (.mtc)", passPath + "proxyForwarding.mt");
        addMtcRoundTripTest("MYT-561 Proxy Hot Loop Parity (.mtc)", passPath + "proxyHotLoop.mt");
        // MYT-750: the method with the types of the interface's runs.
        for (const std::string fixture : {"interfaceMethodOverloads", "proxyForwardsOverloads",
                                          "arrayForNullableElements"})
        {
            addOutputVerificationTest("MYT-750 " + fixture, passPath + fixture + ".mt");
            addMtcRoundTripTest("MYT-750 " + fixture + " (.mtc)", passPath + fixture + ".mt");
        }
        // MYT-652: the interface is declared in an imported file.
        addOutputVerificationTest("MYT-652 Proxy Of An Imported Interface", passPath + "proxyImportedInterface.mt");

        // === MYT-718: the import a generated class needs ===
        addTestFromFile("MYT-718 @Proxyable Without The Import", errorPath + "proxyWithoutImport.mt",
                        TestType::ERROR_EXPECTED,
                        "@Proxyable needs class Proxy: import lib/reflect/Proxy.mt to use it "
                        "(import * from \"../../lib/reflect/Proxy.mt\";)");
        addOutputVerificationTest("MYT-718 @Proxyable Without A Proxy Class Needs No Import",
                                  passPath + "proxyOutsideRulesNeedsNoImport.mt");

        // === MYT-561: OUTSIDE VERSION 1, AND HANDLER ERRORS ===
        addTestFromFile("MYT-561 Null Returned For An int Method",
                        errorPath + "proxyNullReturnForPrimitive.mt", TestType::ERROR_EXPECTED,
                        "InvocationHandler returned null from Tally.count, whose return type is not nullable");
        addTestFromFile("MYT-561 Interface Without @Proxyable", errorPath + "proxyNotProxyable.mt",
                        TestType::ERROR_EXPECTED, "Plain has no proxy class");
        addTestFromFile("MYT-561 Generic Interface", errorPath + "proxyGenericInterface.mt",
                        TestType::ERROR_EXPECTED, "Repo has no proxy class");
        addTestFromFile("MYT-561 Async Interface Method", errorPath + "proxyAsyncMethod.mt",
                        TestType::ERROR_EXPECTED, "Loader has no proxy class");
        addTestFromFile("MYT-561 Inherited Method Declared Again", errorPath + "proxySameNameAndArity.mt",
                        TestType::ERROR_EXPECTED, "Lookup has no proxy class");
        addTestFromFile("MYT-561 A Class Is Not An Interface", errorPath + "proxyNotInterface.mt",
                        TestType::ERROR_EXPECTED, "Thing is not an interface");
    }
}

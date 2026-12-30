#pragma once

#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    class ReflectionTestSuite : public testFramework::TestSuite
    {
    private:
        inline static const std::string passPath = "mType/tests/testFiles/reflection/pass/";
        inline static const std::string errorPath = "mType/tests/testFiles/reflection/error/";

        // MYT-538: pins of today's behaviour and canaries of known defects.
        void setupMyt538Tests();

        // MYT-541: typed, catchable reflection exceptions.
        void setupMyt541Tests();

        // MYT-542: member mirrors keyed by their declaring class.
        void setupMyt542Tests();

        // MYT-543: one canonical script mirror per reflection id.
        void setupMyt543Tests();

        // MYT-544: a Class for every kind (interfaces, arrays, primitives,
        // value classes, type parameters).
        void setupMyt544Tests();

        // MYT-546: member types as Class (breaking: strings moved to *Name()).
        void setupMyt546Tests();

        // MYT-547: getClass() returns a Class for every value.
        void setupMyt547Tests();

        // MYT-548: the reflection parity suite (source / .mtc / .mtcLib),
        // in ReflectionTestSuite_Parity.cpp.
        void setupMyt548Tests();

        // MYT-549: interop calls on resolved targets (reflective invoke and
        // construction, in both tiers).
        void setupMyt549Tests();

        // MYT-550: exact-bound Method.invoke and lookup by parameter types
        // (ReflectionTestSuite_Invocation.cpp, as the two below).
        void setupMyt550Tests();

        // MYT-551: exact constructors, closed generic construction.
        void setupMyt551Tests();

        // MYT-552: target exceptions wrapped in InvocationTargetException.
        void setupMyt552Tests();

        // MYT-553: field access completeness (ReflectionTestSuite_Fields.cpp).
        void setupMyt553Tests();

        // MYT-554: annotation surface completion (ReflectionTestSuite_Annotations.cpp).
        void setupMyt554Tests();

        // MYT-555: the reflection ABI stamp and the host-driven fallbacks of a
        // program without lib/reflect (ReflectionTestSuite_Myt555.cpp).
        void setupMyt555Tests();

        // MYT-556: script-side discovery (ReflectionTestSuite_Discovery.cpp).
        void setupMyt556Tests();

        // MYT-557: reflective arrays (ReflectionTestSuite_Arrays.cpp).
        void setupMyt557Tests();

        // MYT-558: closed-generic member views (ReflectionTestSuite_Views.cpp).
        void setupMyt558Tests();

        // MYT-561: interface proxies, experimental (ReflectionTestSuite_Proxies.cpp).
        void setupMyt561Tests();

        // MYT-651: interface method facts, async and annotations
        // (ReflectionTestSuite_Annotations.cpp).
        void setupMyt651Tests();

        // MYT-656: closed supertypes (ReflectionTestSuite_Views.cpp).
        void setupMyt656Tests();

        // MYT-659: Method.invoke, Field.get / set, Constructor.newInstance
        // without their wrapper frame (ReflectionTestSuite_Myt659.cpp).
        void setupMyt659Tests();

        // MYT-653: the built-in Promise as a member type.
        void setupMyt653Tests();
        void setupMyt717Tests();

        // MYT-647: awaiting an async Method.invoke gives the method's value
        // (ReflectionTestSuite_Invocation.cpp).
        void setupMyt647Tests();

        // MYT-718: getClass() without an import of lib/reflect
        // (ReflectionTestSuite_Myt718.cpp).
        void setupMyt718Tests();

        // MYT-538: a canary is a fixture holding the desired output of a
        // known defect. It is skipped, with today's behaviour as the reason,
        // until the story named in `name` fixes the defect and sets `fixed`.
        void addCanary(bool fixed, const std::string& name, const std::string& file,
                       const std::string& today);

    public:
        explicit ReflectionTestSuite() : TestSuite("Reflection Test Suite") {}
        void setupTests() override;
    };
}

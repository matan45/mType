#pragma once

#include "../testFramework/TestSuite.hpp"

namespace tests::testSuite
{
    class GenericsTestSuite : public testFramework::TestSuite
    {
    private:
        inline static const std::string passPath = "mType/tests/testFiles/generics/pass/";
        inline static const std::string errorPath = "mType/tests/testFiles/generics/error/";

        // MYT-603: generic type resolution fixtures (kept apart from the
        // 800-line setupTests body).
        void registerMyt603Tests();
        // MYT-602 (3): generic static call fixtures.
        void registerMyt602StaticTests();
        // MYT-630 (item 1): method type arguments bind by position.
        void registerMyt630Tests();
        // MYT-498: members inherited from a generic parent, by bare name.
        void registerMyt498Tests();
        // MYT-744: raw parents and class type parameters in static members.
        void registerUnboundParameterTests();
        // MYT-752: a type parameter of the code being compiled is a type of its own.
        void registerTypeParameterTests();
        void registerCallTypeArgumentTests();
    public:
        explicit GenericsTestSuite() : TestSuite("Generics Test Suite") {}
        void setupTests() override;
    };
}
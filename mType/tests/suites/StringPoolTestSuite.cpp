#include "StringPoolTestSuite.hpp"
#include <cstddef>
#include <stdexcept>
#include <string>
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/StringPool.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        // The program holds its literals: a loop that passes one to a call
        // must not take it out of the pool and put it back in every round.
        void literalsStayPooled(services::ScriptInterpreter& interp, const std::string& path)
        {
            const auto& pool = value::StringPool::getInstance();
            const size_t before = pool.getStats().poolMisses;
            interp.runScript(path);
            const size_t misses = pool.getStats().poolMisses - before;
            if (misses >= 10000)
            {
                throw std::runtime_error("texts that were not pooled: " + std::to_string(misses));
            }
        }
    }

    void StringPoolTestSuite::setupTests()
    {
        // Core string pool operations
        addOutputVerificationTest("Basic String Pool Functionality",
                                  stringPoolPath + "basic_string_pool_test.mt");

        addOutputVerificationTest("String Pool Performance Test",
                                  stringPoolPath + "string_pool_performance_test.mt");

        // Integration with classes and objects
        addOutputVerificationTest("String Pool Class Integration",
                                  stringPoolPath + "string_pool_integration_test.mt");


        // Master comprehensive test with detailed validation
        addOutputVerificationTest("String Pool Comprehensive Test",
                                  stringPoolPath + "string_pool_comprehensive_test.mt");


        // Special character handling
        addOutputVerificationTest("String Pool Edge Cases",
                                  stringPoolPath + "string_pool_stress_test.mt");

        // Pool effectiveness measurement
        addOutputVerificationTest("String Pool Effectiveness",
                                  stringPoolPath + "string_pool_efficiency_test.mt");

        // Pool effectiveness measurement
        addOutputVerificationTest("String Pool Single character Stress Test",
                                  stringPoolPath + "debug_single_chars.mt");

        // Parameter string comparison (entityName == "literal" pattern)
        addOutputVerificationTest("String Compare Parameter Pattern",
                                  stringPoolPath + "string_compare_parameter_test.mt");

        // === EDGE CASES ===
        addOutputVerificationTest("StringPool Empty String Identity",
                                  stringPoolPath + "string_pool_empty_string.mt");

        addOutputVerificationTest("StringPool Concat Identity",
                                  stringPoolPath + "string_pool_concat_identity.mt");

        addOutputVerificationTest("StringPool Substring Pooled",
                                  stringPoolPath + "string_pool_substring_pooled.mt");

        addOutputVerificationTest("StringPool Case Conversion",
                                  stringPoolPath + "string_pool_case_conversion.mt");

        addOutputVerificationTest("StringPool Long String",
                                  stringPoolPath + "string_pool_long_string.mt");

        addOutputVerificationTest("StringPool Unicode",
                                  stringPoolPath + "string_pool_unicode.mt");

        addOutputVerificationTest("StringPool Across Scope",
                                  stringPoolPath + "string_pool_across_scope.mt");

        addOutputVerificationTest("StringPool String Wrapper Identity",
                                  stringPoolPath + "string_pool_wrapper_identity.mt");

        addOutputVerificationTest("Strings Longer Than The Pool Takes",
                                  stringPoolPath + "pass/longStrings.mt");
        addMtcRoundTripTest("Strings Longer Than The Pool Takes (.mtc)",
                            stringPoolPath + "pass/longStrings.mt");

        const std::string literalArguments = stringPoolPath + "pass/literalArguments.mt";
        addOutputVerificationTest("Literals As Arguments In A Loop", literalArguments);
        addInterpreterCallbackTest("Literals Stay Pooled While The Program Runs", "",
                                   [literalArguments](services::ScriptInterpreter& interp)
                                   { literalsStayPooled(interp, literalArguments); });

        // === ERROR TESTS ===
        addTestFromFile("Substring Out Of Range",
                        errorPath + "string_substring_out_of_range_error.mt",
                        TestType::ERROR_EXPECTED,
                        "out of bounds");

        addTestFromFile("Substring Negative Start",
                        errorPath + "string_substring_negative_start_error.mt",
                        TestType::ERROR_EXPECTED,
                        "cannot be negative");

        addTestFromFile("String Relational GE Rejected",
                        errorPath + "string_compare_ge_error.mt",
                        TestType::ERROR_EXPECTED,
                        "string_compare_ge_error.mt:4:12: Invalid operation: cannot apply '>=' to string and string");
    }
}

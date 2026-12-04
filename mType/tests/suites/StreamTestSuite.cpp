#include "StreamTestSuite.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    void StreamTestSuite::setupTests()
    {
        // Add pass tests for Stream API functional operations
        addOutputVerificationTest("Stream Basic Operations (filter, map)",
                                  passPath + "streamBasicOperations.mt");

        addOutputVerificationTest("Stream Count Operation",
                                  passPath + "streamCount.mt");

        addOutputVerificationTest("Stream ForEach Operation",
                                  passPath + "streamForEach.mt");

        addOutputVerificationTest("Stream Reduce Operation",
                                  passPath + "streamReduce.mt");

        addOutputVerificationTest("Stream Limit Operation",
                                  passPath + "streamLimit.mt");

        addOutputVerificationTest("Stream Skip Operation",
                                  passPath + "streamSkip.mt");

        addOutputVerificationTest("Stream Distinct Operation",
                                  passPath + "streamDistinct.mt");

        addOutputVerificationTest("Stream AnyMatch Operation",
                                  passPath + "streamAnyMatch.mt");

        addOutputVerificationTest("Stream AllMatch Operation",
                                  passPath + "streamAllMatch.mt");

        addOutputVerificationTest("Stream Operation Chaining",
                                  passPath + "streamChaining.mt");

        addOutputVerificationTest("Stream HashMap Operations",
                                  passPath + "streamHashMap.mt");

        addOutputVerificationTest("Stream HashMap Advanced Operations",
                                  passPath + "streamHashMapAdvanced.mt");

        addOutputVerificationTest("Stream SortedWith Ascending",
                                  passPath + "streamSortedWith.mt");

        addOutputVerificationTest("Stream SortedWith Descending",
                                  passPath + "streamSortedWithDescending.mt");

        addOutputVerificationTest("Stream SortedWith Chaining",
                                  passPath + "streamSortedWithChaining.mt");

        // === CROSS-FEATURE EDGE CASES ===
        addOutputVerificationTest("Stream Empty Array",
                                  passPath + "streamEmptyArray.mt");
        addOutputVerificationTest("Stream Box Conversions",
                                  passPath + "streamBoxConversions.mt");

        // === EDGE CASE COVERAGE ===
        addOutputVerificationTest("Stream FlatMap Mixed Inner",
                                  passPath + "streamFlatMap.mt");
        addOutputVerificationTest("Stream FlatMap Empty Outer",
                                  passPath + "streamFlatMapEmptyOuter.mt");
        addOutputVerificationTest("Stream Peek Chained After Filter",
                                  passPath + "streamPeekChained.mt");
        addOutputVerificationTest("Stream Peek vs ForEach Order",
                                  passPath + "streamPeekVsForEachOrder.mt");
        addOutputVerificationTest("Stream Peek Without Terminal",
                                  passPath + "streamPeekNotConsumed.mt");
        addOutputVerificationTest("Stream Min/Max Basic",
                                  passPath + "streamMinMaxBasic.mt");
        addOutputVerificationTest("Stream Min/Max Ties",
                                  passPath + "streamMinMaxTies.mt");
        addOutputVerificationTest("Stream Reduce Without Identity",
                                  passPath + "streamReduceNoIdentity.mt");
        addOutputVerificationTest("Stream Reduce Single Element",
                                  passPath + "streamReduceNoIdentitySingleElement.mt");
        addOutputVerificationTest("Stream NoneMatch",
                                  passPath + "streamNoneMatch.mt");
        addOutputVerificationTest("Stream From LinkedList",
                                  passPath + "streamLinkedListSource.mt");
        addOutputVerificationTest("Stream Empty Terminals",
                                  passPath + "streamEmptyTerminals.mt");

        // === FACTORY METHODS ===
        addOutputVerificationTest("Stream Range (half-open)",
                                  passPath + "streamRange.mt");
        addOutputVerificationTest("Stream RangeClosed (inclusive)",
                                  passPath + "streamRangeClosed.mt");
        addOutputVerificationTest("Stream FromIterable",
                                  passPath + "streamFromIterable.mt");

        // === ADDITIONAL COLLECTION SOURCES ===
        addOutputVerificationTest("Stream From HashSet",
                                  passPath + "streamHashSetSource.mt");
        addOutputVerificationTest("Stream From ArrayQueue",
                                  passPath + "streamArrayQueueSource.mt");
        addOutputVerificationTest("Stream From Stack",
                                  passPath + "streamStackSource.mt");

        // === ERROR TESTS (MYT-567) ===
        // Every error test pins a message substring: an unpinned ERROR_EXPECTED
        // passes on any exception, which let 7 fixtures stay green on a compile
        // error (a nonexistent Streams::fromCollection). Verdicts per fixture
        // are recorded on MYT-567. Several pins are tripwires on today's
        // behaviour and are expected to flip; re-pin them in the story that
        // changes the behaviour:
        // - MYT-572 (fail-loud streams): the null-function-argument pins
        //   ("CALL_METHOD requires...", the VM fallback for a null receiver),
        //   the sorted() raw-string-throw pin, and the three canaries below.
        // - MYT-576 (natural ordering): replaces streamSortedThrows.
        // - MYT-577 (min/reduce return T?): streamMinEmpty and
        //   streamReduceMapperThrows assign the result to a non-nullable Int
        //   and are expected to stop compiling. The "Cannot unbox Int" pin also
        //   depends on Int.getValue() being lowered to INVOKE_INT_GET_VALUE.

        // MYT-567 verdict DOES NOT THROW for three fixtures; they stay
        // registered as skipped canaries with their target pins. Flip to true
        // when MYT-572 lands (MYT-572 AC8 re-enables them).
        constexpr bool kMyt572FailLoudStreamsFixed = false;

        // === REUSE DETECTION ===
        addTestFromFile("Stream Reuse After Terminal Operation",
                       errorPath + "streamReuse.mt",
                       TestType::ERROR_EXPECTED,
                       "Stream has already been operated upon or closed");

        if (kMyt572FailLoudStreamsFixed)
        {
            addTestFromFile("Stream Reuse After Intermediate Operation",
                           errorPath + "streamReuseIntermediate.mt",
                           TestType::ERROR_EXPECTED,
                           "Stream has already been operated upon or closed");
        }
        else
        {
            addSkippedTest("Stream Reuse After Intermediate Operation",
                           "MYT-572 (fail-loud streams) canary: DOES NOT THROW today - "
                           "intermediate operations never mark the parent stream consumed, "
                           "so forEach on the drained parent prints nothing. Flip "
                           "kMyt572FailLoudStreamsFixed when MYT-572 lands. Fixture: "
                           + errorPath + "streamReuseIntermediate.mt");
        }

        // === NULL FUNCTION ARGUMENTS ===
        // Not rejected at compile time: interface-method parameters count as
        // nullable. The null fails at the first call on it inside StreamImpl.
        addTestFromFile("Stream Null Predicate",
                       errorPath + "streamNullPredicate.mt",
                       TestType::ERROR_EXPECTED,
                       "CALL_METHOD requires an object instance or lambda");

        addTestFromFile("Stream Null Mapper Function",
                       errorPath + "streamNullMapper.mt",
                       TestType::ERROR_EXPECTED,
                       "CALL_METHOD requires an object instance or lambda");

        addTestFromFile("Stream Null Consumer",
                       errorPath + "streamNullConsumer.mt",
                       TestType::ERROR_EXPECTED,
                       "CALL_METHOD requires an object instance or lambda");

        addTestFromFile("Stream anyMatch Null Predicate",
                       errorPath + "streamAnyMatchNullPredicate.mt",
                       TestType::ERROR_EXPECTED,
                       "CALL_METHOD requires an object instance or lambda");

        addTestFromFile("Stream allMatch Null Predicate",
                       errorPath + "streamAllMatchNullPredicate.mt",
                       TestType::ERROR_EXPECTED,
                       "CALL_METHOD requires an object instance or lambda");

        addTestFromFile("Stream noneMatch Null Predicate",
                       errorPath + "streamNoneMatchNullPredicate.mt",
                       TestType::ERROR_EXPECTED,
                       "CALL_METHOD requires an object instance or lambda");

        addTestFromFile("Stream sortedWith Null Comparator",
                       errorPath + "streamSortedWithNullComparator.mt",
                       TestType::ERROR_EXPECTED,
                       "CALL_METHOD requires an object instance or lambda");

        // === ARGUMENT VALIDATION ===
        if (kMyt572FailLoudStreamsFixed)
        {
            addTestFromFile("Stream Limit with Negative Value",
                           errorPath + "streamLimitNegative.mt",
                           TestType::ERROR_EXPECTED,
                           "IllegalArgumentException");

            addTestFromFile("Stream Skip with Negative Value",
                           errorPath + "streamSkipNegative.mt",
                           TestType::ERROR_EXPECTED,
                           "IllegalArgumentException");
        }
        else
        {
            addSkippedTest("Stream Limit with Negative Value",
                           "MYT-572 (fail-loud streams) canary: DOES NOT THROW today - "
                           "limit(-5) yields an empty stream. Flip "
                           "kMyt572FailLoudStreamsFixed when MYT-572 lands. Fixture: "
                           + errorPath + "streamLimitNegative.mt");

            addSkippedTest("Stream Skip with Negative Value",
                           "MYT-572 (fail-loud streams) canary: DOES NOT THROW today - "
                           "skip(-3) skips nothing. Flip "
                           "kMyt572FailLoudStreamsFixed when MYT-572 lands. Fixture: "
                           + errorPath + "streamSkipNegative.mt");
        }

        // === EXCEPTIONS FROM USER LAMBDAS PROPAGATE ===
        addTestFromFile("Stream Filter Predicate Throws",
                       errorPath + "streamFilterPredicateThrows.mt",
                       TestType::ERROR_EXPECTED,
                       "RuntimeException: boom from filter");

        addTestFromFile("Stream Map Mapper Throws",
                       errorPath + "streamMapMapperThrows.mt",
                       TestType::ERROR_EXPECTED,
                       "RuntimeException: boom from map");

        addTestFromFile("Stream Reduce Accumulator Throws",
                       errorPath + "streamReduceMapperThrows.mt",
                       TestType::ERROR_EXPECTED,
                       "RuntimeException: boom from reduce");

        // === EMPTY-STREAM RESULTS AND STUBS ===
        addTestFromFile("Stream Min On Empty",
                       errorPath + "streamMinEmpty.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot unbox Int");

        // sorted() throws a raw string, which the VM rejects; its own text is lost.
        addTestFromFile("Stream sorted() Always Throws",
                       errorPath + "streamSortedThrows.mt",
                       TestType::ERROR_EXPECTED,
                       "Only classes that inherit from Exception can be thrown");
    }
}

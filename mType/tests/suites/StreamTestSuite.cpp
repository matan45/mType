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
        // - MYT-572 (fail-loud streams, landed): null function arguments and
        //   negative limit/skip throw IllegalArgumentException when the
        //   operation is called; reuse throws IllegalStateException; sorted()
        //   throws UnsupportedOperationException until MYT-576.
        // - MYT-576 (natural ordering): replaces streamSortedThrows.
        // - MYT-577 (min/reduce return T?, landed): streamMinEmpty and
        //   streamReduceMapperThrows now hold the result in an Int?. Calling
        //   getValue() on it unchecked is a compile error (streamMinEmpty), and
        //   so is assigning it to a plain Int (MYT-624).
        // - MYT-615 (interface parameters record `?`, landed): a `Predicate<Int>?`
        //   argument for a parameter declared without `?` is a compile error.
        //   The six null-function fixtures below are pinned to it; the
        //   run-time IllegalArgumentException of MYT-572 is kept by the pass
        //   fixture streamNullFunctionsAtRunTime.mt (nulls from unset array
        //   elements). streamNullMapper still reaches run time: map<R>'s
        //   parameter names the method's type parameter.

        // MYT-567 verdict DOES NOT THROW for three fixtures; they were
        // registered as skipped canaries with their target pins. MYT-572 AC8
        // re-enabled them.
        constexpr bool kMyt572FailLoudStreamsFixed = true;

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
        // Rejected at compile time since MYT-615 (the interface signature
        // records each parameter's `?`). A null that still gets there at run
        // time is rejected by StreamImpl when the operation is called
        // (MYT-572, IllegalArgumentException): streamNullFunctionsAtRunTime.mt.
        addTestFromFile("Stream Null Predicate",
                       errorPath + "streamNullPredicate.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot pass nullable value to non-nullable parameter 1 of 'filter'");

        addTestFromFile("Stream Null Mapper Function",
                       errorPath + "streamNullMapper.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot pass nullable value to non-nullable parameter 1 of 'map'");

        addTestFromFile("Stream Null Consumer",
                       errorPath + "streamNullConsumer.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot pass nullable value to non-nullable parameter 1 of 'forEach'");

        addTestFromFile("Stream anyMatch Null Predicate",
                       errorPath + "streamAnyMatchNullPredicate.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot pass nullable value to non-nullable parameter 1 of 'anyMatch'");

        addTestFromFile("Stream allMatch Null Predicate",
                       errorPath + "streamAllMatchNullPredicate.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot pass nullable value to non-nullable parameter 1 of 'allMatch'");

        addTestFromFile("Stream noneMatch Null Predicate",
                       errorPath + "streamNoneMatchNullPredicate.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot pass nullable value to non-nullable parameter 1 of 'noneMatch'");

        addTestFromFile("Stream sortedWith Null Comparator",
                       errorPath + "streamSortedWithNullComparator.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot pass nullable value to non-nullable parameter 1 of 'sorted'");

        // === ARGUMENT VALIDATION ===
        if (kMyt572FailLoudStreamsFixed)
        {
            addTestFromFile("Stream Limit with Negative Value",
                           errorPath + "streamLimitNegative.mt",
                           TestType::ERROR_EXPECTED,
                           "IllegalArgumentException: Stream.limit: maxSize must not be negative, was -5");

            addTestFromFile("Stream Skip with Negative Value",
                           errorPath + "streamSkipNegative.mt",
                           TestType::ERROR_EXPECTED,
                           "IllegalArgumentException: Stream.skip: n must not be negative, was -3");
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
                       "Cannot call method 'getValue' on nullable receiver");

        // REMOVED - streamSortedThrows ("Stream sorted() Always Throws"): MYT-576
        // implemented natural ordering; replaced by the two tests below.
        addOutputVerificationTest("MYT-576 Stream sorted() Natural Order",
                                  passPath + "streamSortedNatural.mt");
        addOutputVerificationTest("MYT-741 Stream sorted() On Inherited Comparable",
                                  passPath + "streamSortedInheritedComparable.mt");
        addTestFromFile("MYT-576 Stream sorted() On Non-Comparable Elements",
                       errorPath + "streamSortedNotComparable.mt",
                       TestType::ERROR_EXPECTED,
                       "ClassCastException: Stream.sorted: element Plain@");

        // === MYT-572 FAIL-LOUD, LAZY STREAMS ===
        addOutputVerificationTest("MYT-572 sortedWith Is Lazy",
                                  passPath + "streamSortedWithIsLazy.mt");
        addOutputVerificationTest("MYT-572 filter(p).limit(k) Does Not Read Ahead",
                                  passPath + "streamFilterLimitNoReadAhead.mt");
        addOutputVerificationTest("MYT-572 distinct().limit(k) Does Not Read Ahead",
                                  passPath + "streamDistinctLimitNoReadAhead.mt");
        addOutputVerificationTest("MYT-572 Terminal Operations Close The Source In A Finally",
                                  passPath + "streamCloseOnThrow.mt");
        addOutputVerificationTest("MYT-572 Stream Exceptions Are Typed And Catchable",
                                  passPath + "streamTypedExceptionsCatchable.mt");
        addOutputVerificationTest("MYT-615 Null Functions Reaching Stream Operations At Run Time",
                                  passPath + "streamNullFunctionsAtRunTime.mt");
        // Inner sequences of 8 elements, under the MYT-254 depth-2 OSR threshold.
        addOutputVerificationTest("MYT-572 Fail-Loud Pipelines HotLoop",
                                  passPath + "streamFailLoudHot.mt");

        // === MYT-577 TERMINALS WITH NULLABLE RESULTS ===
        // findFirst/min/max/reduce/minBy/maxBy return T? (null when empty);
        // fold reduces to another type; sums and average accumulate in a
        // primitive. AC2 migration: 8 sites in 6 fixtures (streamMinEmpty,
        // streamReduceMapperThrows, streamMinMaxBasic, streamMinMaxTies,
        // streamReduceNoIdentity, streamReduceNoIdentitySingleElement).
        addOutputVerificationTest("MYT-577 findFirst", passPath + "streamFindFirst.mt");
        addOutputVerificationTest("MYT-577 findFirst Pulls One Element",
                                  passPath + "streamFindFirstShortCircuits.mt");
        addOutputVerificationTest("MYT-577 min/max Return T?", passPath + "streamMinMaxNullable.mt");
        addOutputVerificationTest("MYT-577 reduce Returns T?", passPath + "streamReduceNullable.mt");
        addOutputVerificationTest("MYT-577 fold To Another Type", passPath + "streamFoldToOtherType.mt");
        addOutputVerificationTest("MYT-577 minBy/maxBy", passPath + "streamMinByMaxBy.mt");
        addOutputVerificationTest("MYT-577 minBy/maxBy First Among Ties", passPath + "streamMinByTies.mt");
        addOutputVerificationTest("MYT-577 sumInt/sumFloat", passPath + "streamSumIntSumFloat.mt");
        addOutputVerificationTest("MYT-577 average", passPath + "streamAverage.mt");
        addOutputVerificationTest("MYT-577 joinToString", passPath + "streamJoinToString.mt");
        addOutputVerificationTest("MYT-577 New Terminals On An Empty Stream",
                                  passPath + "streamTerminalsEmpty.mt");
        // Sequences of at most 8 elements, under the MYT-254 depth-2 OSR threshold.
        addOutputVerificationTest("MYT-577 New Terminals HotLoop", passPath + "streamTerminalsHot.mt");
        addTestFromFile("MYT-577 min() Result Used Without A Null Check",
                       errorPath + "streamMinUncheckedNullable_error.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot call method 'getValue' on nullable receiver");
        addTestFromFile("MYT-577 average() On An Empty Stream Throws",
                       errorPath + "streamAverageEmptyThrows.mt",
                       TestType::ERROR_EXPECTED,
                       "NoSuchElementException: Stream.average: stream is empty");
        // Was the failing canary of MYT-624: a nullable expression could be
        // assigned to a non-nullable declaration, so `Int m = s.min(cmp);`
        // compiled and the script ran to completion.
        addTestFromFile("MYT-577 Int m = s.min(cmp) Does Not Compile",
                       errorPath + "streamMinAssignNonNullable_error.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot assign nullable value to non-nullable type 'Int'");

        // === MYT-578 COLLECTORS ===
        addOutputVerificationTest("MYT-578 Collectors toList", passPath + "collectToList.mt");
        addOutputVerificationTest("MYT-578 Collectors toSet", passPath + "collectToSet.mt");
        addOutputVerificationTest("MYT-578 Collectors toMap", passPath + "collectToMap.mt");
        addOutputVerificationTest("MYT-578 Collectors groupingBy Native Key",
                                  passPath + "collectGroupingByNativeKey.mt");
        addOutputVerificationTest("MYT-578 Collectors groupingBy User Key",
                                  passPath + "collectGroupingByUserKey.mt");
        addOutputVerificationTest("MYT-578 Collectors partitioningBy", passPath + "collectPartitioningBy.mt");
        addOutputVerificationTest("MYT-578 Collectors counting", passPath + "collectCounting.mt");
        addOutputVerificationTest("MYT-578 Collectors joining", passPath + "collectJoining.mt");
        addOutputVerificationTest("MYT-578 Collect An Empty Stream", passPath + "collectEmptyStream.mt");
        addOutputVerificationTest("MYT-578 Collectors Import Orders", passPath + "collectImportOrders.mt");
        addOutputVerificationTest("MYT-578 Collect HotLoop", passPath + "collectHot.mt");
        addTestFromFile("MYT-578 toMap Duplicate Key Throws",
                       errorPath + "collectToMapDuplicateKey.mt",
                       TestType::ERROR_EXPECTED,
                       "IllegalStateException: Collectors.toMap: duplicate key 1");
        addTestFromFile("MYT-578 A Collector Is Single-Use",
                       errorPath + "collectorReuse.mt",
                       TestType::ERROR_EXPECTED,
                       "IllegalStateException: Collector has already been used");

        // === MYT-579 INTERMEDIATES AND SOURCES ===
        addOutputVerificationTest("MYT-579 takeWhile", passPath + "streamTakeWhile.mt");
        addOutputVerificationTest("MYT-579 dropWhile", passPath + "streamDropWhile.mt");
        addOutputVerificationTest("MYT-579 distinct Uses equals/hashCode",
                                  passPath + "streamDistinctUsesEquals.mt");
        addOutputVerificationTest("MYT-579 distinctBy", passPath + "streamDistinctBy.mt");
        addOutputVerificationTest("MYT-579 sortedBy", passPath + "streamSortedBy.mt");
        addOutputVerificationTest("MYT-579 sortedBy Is Stable", passPath + "streamSortedByStable.mt");
        addOutputVerificationTest("MYT-579 zip", passPath + "streamZip.mt");
        addOutputVerificationTest("MYT-579 zip Uneven Lengths", passPath + "streamZipUnevenLengths.mt");
        addOutputVerificationTest("MYT-579 chunk", passPath + "streamChunk.mt");
        addOutputVerificationTest("MYT-579 Streams::concat", passPath + "streamConcat.mt");
        addOutputVerificationTest("MYT-579 Streams::iterate With limit", passPath + "streamIterateLimit.mt");
        addOutputVerificationTest("MYT-579 Streams::iterate filter Then limit",
                                  passPath + "streamIterateFilterLimit.mt");
        addOutputVerificationTest("MYT-579 Streams::generate With takeWhile",
                                  passPath + "streamGenerateTakeWhile.mt");
        addOutputVerificationTest("MYT-579 New Intermediates HotLoop", passPath + "streamNewOpsHot.mt");
        addTestFromFile("MYT-579 chunk(0) Throws",
                       errorPath + "streamChunkZeroThrows.mt",
                       TestType::ERROR_EXPECTED,
                       "IllegalArgumentException: Stream.chunk: size must be positive, was 0");
        addTestFromFile("MYT-579 concat Consumes Its Parents",
                       errorPath + "streamConcatReusedParent.mt",
                       TestType::ERROR_EXPECTED,
                       "IllegalStateException: Stream has already been operated upon or closed");

        // === MYT-582 JAVA-SHAPED OVERLOADS ===
        addOutputVerificationTest("MYT-582 sorted(Comparator) Overload",
                                  passPath + "streamSortedComparatorOverload.mt");
        addOutputVerificationTest("MYT-582 reduce(identity, op) Overload",
                                  passPath + "streamReduceIdentityOverload.mt");

        // === MYT-585 GROUPS IN ORDER OF FIRST OCCURRENCE ===
        addOutputVerificationTest("MYT-585 groupingBy And toMap Keep First-Occurrence Order",
                                  passPath + "groupingByFirstOccurrenceOrder.mt");

        // === MYT-583 REMOVED NAMES ===
        addTestFromFile("MYT-583 Removed Name sortedWith",
                       errorPath + "removedNameSortedWith.mt",
                       TestType::ERROR_EXPECTED,
                       "Method 'sortedWith' not found in interface 'Stream' or its parent interfaces");
    }
}

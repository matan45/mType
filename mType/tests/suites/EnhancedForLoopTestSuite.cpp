#include "EnhancedForLoopTestSuite.hpp"
#include <cstdint>
#include <stdexcept>
#include <string>
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        const std::string kSourceLibrary =
            "import * from \"exceptions/Exception.mt\";\n"
            "import * from \"primitives/Int.mt\";\n"
            "import * from \"Iterable.mt\";\n"
            "import * from \"Iterator.mt\";\n"
            "class Source implements Iterable<Int>, Iterator<Int> {\n"
            "  public static int open = 0;\n"
            "  private int at = 0;\n"
            "  public constructor() {}\n"
            "  public function iterator(): Iterator<Int> { Source::open = Source::open + 1; this.at = 0; return this; }\n"
            "  public function toArray(): Int[] { return new Int[0]; }\n"
            "  public function hasNext(): bool { return this.at < 3; }\n"
            "  public function next(): Int { this.at = this.at + 1; return new Int(this.at); }\n"
            "  public function close(): void { Source::open = Source::open - 1; }\n"
            "  public static function sum(int bad): int {\n"
            "    int sum = 0;\n"
            "    for (Int x : new Source()) {\n"
            "      if (x.getValue() == bad) { throw new Exception(\"bad\"); }\n"
            "      sum = sum + x.getValue();\n"
            "    }\n"
            "    return sum;\n  }\n}\n";

        const std::string kSourceProgram =
            "import lib \"SourceLib\";\n"
            "import * from \"exceptions/Exception.mt\";\n"
            "import * from \"primitives/Int.mt\";\n"
            "class App {\n"
            "  public static function run(int n): int {\n"
            "    int seen = 0;\n"
            "    for (int i = 0; i < n; i++) {\n"
            "      try { seen = seen + Source::sum(i % 4); }\n"
            "      catch (Exception e) { seen = seen + 1000 * Source::open; }\n"
            "      try { for (Int x : new Source()) { if (i % 2 == 0) { throw new Exception(\"here\"); } } }\n"
            "      catch (Exception e) { seen = seen + 1000 * Source::open + 1; }\n"
            "    }\n"
            "    return seen;\n  }\n}\n";

        // The handler that closes the iterator, in code of a .mtcLib.
        void checkLibraryForEach(services::ScriptInterpreter& interp)
        {
            TempProjects projects("foreachlib");
            const auto library = projects.library("SourceLib", kSourceLibrary);
            loadWithLibraries(interp, projects.program(kSourceProgram, "SourceLib"), {library});
            const value::Value seen = interp.callStaticMethod("App", "run", {value::Value(int64_t{800})});
            // 200 sums of 6 that no element stops, 400 exceptions of the program.
            if (!value::isInt(seen) || value::asInt(seen) != 1600)
                throw std::runtime_error("every iterator should be closed when its loop throws");
        }
    }

    void EnhancedForLoopTestSuite::setupTests()
    {
        // Add pass tests for enhanced for-loop syntax: for(T x : collection)
        addOutputVerificationTest("Enhanced For-Loop with ArrayList",
                                  passPath + "forEachArrayList.mt");

        addOutputVerificationTest("Enhanced For-Loop with HashSet",
                                  passPath + "forEachHashSet.mt");

        addOutputVerificationTest("Enhanced For-Loop with HashMap",
                                  passPath + "forEachHashMap.mt");

        addOutputVerificationTest("Enhanced For-Loop with LinkedList",
                                  passPath + "forEachLinkedList.mt");

        addOutputVerificationTest("Enhanced For-Loop with Queue",
                                  passPath + "forEachQueue.mt");

        addOutputVerificationTest("Enhanced For-Loop with Stack",
                                  passPath + "forEachStack.mt");

        addOutputVerificationTest("Nested Enhanced For-Loops",
                                  passPath + "forEachNested.mt");

        addOutputVerificationTest("Enhanced For-Loop with Empty Collection",
                                  passPath + "forEachEmpty.mt");

        addOutputVerificationTest("Enhanced For-Loop with Generic Class Context",
                                  passPath + "forEachGenericClass.mt");

        // === CROSS-FEATURE EDGE CASES ===
        addOutputVerificationTest("ForEach TryCatch Generic Collection",
                                  passPath + "forEachTryCatchGenericCollection.mt");

        // === CONTROL-FLOW & RESOURCE-CLEANUP EDGE CASES ===
        addOutputVerificationTest("ForEach Break",
                                  passPath + "forEachBreak.mt");

        addOutputVerificationTest("ForEach Continue",
                                  passPath + "forEachContinue.mt");

        addOutputVerificationTest("ForEach Return Early From Function",
                                  passPath + "forEachReturnEarly.mt");

        addOutputVerificationTest("ForEach Nested Same Collection",
                                  passPath + "forEachNestedSameCollection.mt");

        addOutputVerificationTest("ForEach Over Stream Result Array",
                                  passPath + "forEachOverStreamResultArray.mt");

        addOutputVerificationTest("ForEach Throw In Body Then Re-Iterate",
                                  passPath + "forEachThrowInBodyClose.mt");

        addOutputVerificationTest("ForEach LinkedList Break/Continue",
                                  passPath + "forEachLinkedListBreakContinue.mt");

        // === ADDITIONAL EDGE-CASE COVERAGE ===
        addOutputVerificationTest("ForEach Single Element",
                                  passPath + "forEachSingleElement.mt");

        addOutputVerificationTest("ForEach Empty Body",
                                  passPath + "forEachEmptyBody.mt");

        addOutputVerificationTest("ForEach Back-To-Back Same Collection",
                                  passPath + "forEachBackToBackSameCollection.mt");

        addOutputVerificationTest("ForEach Three-Level Nested With Inner Break",
                                  passPath + "forEachThreeNestedBreakInner.mt");

        addOutputVerificationTest("ForEach Over Method Call Result",
                                  passPath + "forEachOverMethodCallResult.mt");

        addOutputVerificationTest("ForEach Over This.Field",
                                  passPath + "forEachOverThisField.mt");

        addOutputVerificationTest("ForEach Loop Var Shadows Outer",
                                  passPath + "forEachShadowOuter.mt");

        addOutputVerificationTest("ForEach With Lambda In Body",
                                  passPath + "forEachWithLambdaInBody.mt");

        // === ARRAY ITERATION ===
        addOutputVerificationTest("ForEach Over int[] Primitive Array",
                                  passPath + "forEachIntArray.mt");

        addOutputVerificationTest("ForEach Over float[] Primitive Array",
                                  passPath + "forEachFloatArray.mt");

        addOutputVerificationTest("ForEach Over bool[] Primitive Array",
                                  passPath + "forEachBoolArray.mt");

        addOutputVerificationTest("ForEach Over String[] Class Array",
                                  passPath + "forEachStringArray.mt");

        addOutputVerificationTest("ForEach Over User Class Array",
                                  passPath + "forEachClassArray.mt");

        // MYT-569: no imports, so ArrayIteratorHelper is never registered;
        // every array-source shape must take the compiler's index-loop path.
        addOutputVerificationTest("forEachArrayWithoutStreamImport",
                                  passPath + "forEachArrayWithoutStreamImport.mt");

        // === POLYMORPHIC / INHERITANCE ITERATION ===
        addOutputVerificationTest("ForEach Polymorphic Elements",
                                  passPath + "forEachPolymorphicElements.mt");

        addOutputVerificationTest("ForEach Interface-Typed Loop Var",
                                  passPath + "forEachInterfaceTypedLoopVar.mt");

        // === ITERATION OVER EXPRESSION RESULTS ===
        addOutputVerificationTest("ForEach Cast Result",
                                  passPath + "forEachCastResult.mt");
        // ForEach Ternary Result is in the MYT-350 section below: it hit the
        // same Object-typed-iterable bug as the nested-generic fixtures.

        // === CONCURRENT MODIFICATION ===
        addOutputVerificationTest("ForEach Read Field Mutated In Body",
                                  passPath + "forEachReadFieldMutatedInBody.mt");
        // REMOVED - forEachMutateUnderlyingList (structural mutation of the
        // iterated collection does not throw in mType; whether that's by
        // design or a missing safety check is undetermined. If we decide
        // it's a bug, file a ticket and restore as an ERROR_EXPECTED canary).
        // REMOVED - forEachNonNullableOverNullableSource (the construct
        // depended on `Box?[]` declaration syntax, which the parser rejects;
        // there's no other obvious way to express a nullable-element source
        // without invoking the same unsupported syntax).

        // === HOT-LOOP / JIT VARIANTS ===
        addOutputVerificationTest("ForEach int[] HotLoop",
                                  passPath + "forEachIntArrayHotLoop.mt");

        addOutputVerificationTest("ForEach ArrayList<Int> HotLoop",
                                  passPath + "forEachArrayListHotLoop.mt");

        // === NULLABLE ELEMENT TYPES ===
        addOutputVerificationTest("ForEach Nullable Element Type",
                                  passPath + "forEachNullableElementType.mt");

        // === LOOP-VARIABLE SEMANTICS ===
        addOutputVerificationTest("ForEach Loop Var Reassign Allowed",
                                  passPath + "forEachLoopVarReassign.mt");

        // === MYT-350: FOR-EACH OVER A SOURCE WHOSE STATIC TYPE WAS LOST ===
        // Were keep-failing canaries: for-each rejected the loop with MT-E2007
        // whenever the source expression's static type collapsed to Object
        // (nested generic collections, 2D primitive arrays, a ternary
        // result). MYT-350 is fixed and these pass; MYT-620 (item 2) dropped
        // the CANARY label.
        addOutputVerificationTest("MYT-350 ForEach Nested Generic Collection",
                                  passPath + "forEachNestedGenericCollection.mt");

        addOutputVerificationTest("MYT-350 ForEach Nested int[][] 2D",
                                  passPath + "forEachNestedIntArray2D.mt");

        addOutputVerificationTest("MYT-350 ForEach Ternary Result",
                                  passPath + "forEachTernaryResult.mt");

        // Add error tests for iterator type safety
        addTestFromFile("For-Each on Non-Iterable Type",
                       errorPath + "forEachNonIterable.mt",
                       TestType::ERROR_EXPECTED);

        addTestFromFile("For-Each with Type Mismatch",
                       errorPath + "forEachTypeMismatch.mt",
                       TestType::ERROR_EXPECTED);

        addTestFromFile("For-Each with Primitive Type Mismatch",
                       errorPath + "forEachPrimitiveMismatch.mt",
                       TestType::ERROR_EXPECTED);

        addTestFromFile("For-Each on Null Collection",
                       errorPath + "forEachNullCollection.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot iterate over a value that may be null");

        // === ADDED ERROR PATHS ===
        addTestFromFile("For-Each Final Loop Var Rejects Reassignment",
                       errorPath + "forEachFinalLoopVarReassign.mt",
                       TestType::ERROR_EXPECTED);

        // === MYT-614 (ITEM 1): INTERFACE-TYPED SOURCES ===
        // The source's element type is the X of its Iterable<X> supertype,
        // found through `extends` / `implements`. A source used to have to be
        // a class ("class definition not found" for List<Int> xs), and the
        // element type was the first type argument of its static type. The
        // stdlib interfaces are covered by collections/pass/ifaceIterableForEach.mt.
        addOutputVerificationTest("MYT-614 ForEach Interface-Typed Source HotLoop",
                                  passPath + "forEachInterfaceTypedHotLoop.mt");

        addOutputVerificationTest("MYT-614 ForEach Over Interface-Typed Field",
                                  passPath + "forEachInterfaceTypedField.mt");

        addOutputVerificationTest("MYT-614 ForEach Over User Interfaces Extending Iterable",
                                  passPath + "forEachUserInterfaceExtendsIterable.mt");

        addOutputVerificationTest("MYT-614 ForEach Over Non-Generic User Iterable Class",
                                  passPath + "forEachUserIterableClass.mt");

        addOutputVerificationTest("MYT-614 ForEach Over Subclass Of Generic Collection",
                                  passPath + "forEachSubclassOfGenericCollection.mt");

        addTestFromFile("MYT-614 ForEach Interface Source Element Type Mismatch",
                       errorPath + "forEachInterfaceElementMismatch.mt",
                       TestType::ERROR_EXPECTED,
                       ": For-each loop variable type 'Int' is incompatible with iterator element type 'String'");

        addTestFromFile("MYT-614 ForEach On Interface That Is Not Iterable",
                       errorPath + "forEachNonIterableInterface.mt",
                       TestType::ERROR_EXPECTED,
                       "forEachNonIterableInterface.mt:12:14: Cannot use for-each loop on type 'Counter': "
                       "it does not implement Iterable<T>");

        // Unpinned like its class twin ("For-Each on Null Collection"): the
        // run-time error is worded differently by the interpreter and by the
        // JIT iterator helper.
        addTestFromFile("MYT-614 ForEach On Null Interface-Typed Collection",
                       errorPath + "forEachNullInterfaceCollection.mt",
                       TestType::ERROR_EXPECTED,
                       "Cannot iterate over null");

        // === MYT-619: A SOURCE'S SHAPE DOES NOT OVERRIDE ITS TYPE ===
        // A call named toArray() and an indexed source (`lists[0]`) used to be
        // compiled as array loops whatever their type, and failed at run time
        // with "ARRAY_LENGTH_LOCAL: Invalid array type". The shape now decides
        // only when the type is unknown (an unbound `T[]`, a receiver typed by
        // a type parameter).
        addOutputVerificationTest("MYT-619 ForEach Over User toArray() Returning ArrayList",
                                  passPath + "forEachUserToArrayNonArray.mt");

        addOutputVerificationTest("MYT-619 ForEach Over User toArray() Returning LinkedList",
                                  passPath + "forEachUserToArrayReturnsLinkedList.mt");

        addOutputVerificationTest("MYT-619 ForEach Over User toArray() Returning List Interface",
                                  passPath + "forEachUserToArrayReturnsInterfaceList.mt");

        addTestFromFile("MYT-619 ForEach Over User toArray() Returning Non-Iterable",
                       errorPath + "forEachUserToArrayNonIterable.mt",
                       TestType::ERROR_EXPECTED,
                       "forEachUserToArrayNonIterable.mt:20:14: Cannot use for-each loop on type 'Dog': "
                       "it does not implement Iterable<T>");

        addOutputVerificationTest("MYT-619 ForEach Over toArray() Inside Generic Class Stays Array",
                                  passPath + "forEachGenericThisToArray.mt");

        addOutputVerificationTest("MYT-619 ForEach Over Stdlib toArray() Stays Array",
                                  passPath + "forEachStdlibToArrayDirect.mt");

        addOutputVerificationTest("MYT-619 ForEach Over Element Of Array Of Lists",
                                  passPath + "forEachElementOfArrayOfLists.mt");

        // === MYT-620 (item 9): SOURCES THE COMPILER COULD NOT NAME ===
        // A type parameter with an Iterable bound, `this.all()` returning
        // `ArrayList<T>`, a value class implementing Iterable (GET_ITERATOR
        // took object instances only), and a toArray() call on a receiver
        // typed by a type parameter (an array loop for its name; it now takes
        // an array or an Iterable).
        addOutputVerificationTest("MYT-620 ForEach Over Type Parameter, Value Class And Untyped Sources",
                                  passPath + "myt620ForEachTypeParameterAndUntypedSources.mt");

        addTestFromFile("MYT-620 ForEach Over Unbound Type Parameter Is A Compile Error",
                       errorPath + "myt620ForEachUnboundTypeParameter.mt",
                       TestType::ERROR_EXPECTED,
                       "myt620ForEachUnboundTypeParameter.mt:8:14: Cannot use for-each loop on type 'T': "
                       "the type parameter 'T' is not bound to an Iterable");

        addOutputVerificationTest("ForEach Over ArrayList Variable Runs An Overridden iterator()",
                                  passPath + "forEachOverriddenListIterator.mt");
        addMtcRoundTripTest("ForEach Over ArrayList Variable Runs An Overridden iterator() (.mtc)",
                            passPath + "forEachOverriddenListIterator.mt");

        addOutputVerificationTest("MYT-738 Exceptions And close() Of An Iterator",
                                  passPath + "myt738IteratorMethods.mt");
        addMtcRoundTripTest("MYT-738 Exceptions And close() Of An Iterator (.mtc)",
                            passPath + "myt738IteratorMethods.mt");
        addOutputVerificationTest("MYT-754 An Exception Closes The Iterator Of A For-Each",
                                  passPath + "forEachClosesOnThrow.mt");
        addMtcRoundTripTest("MYT-754 An Exception Closes The Iterator Of A For-Each (.mtc)",
                            passPath + "forEachClosesOnThrow.mt");
        addInterpreterCallbackTest("MYT-754 An Exception Closes The Iterator Of A For-Each (.mtcLib)", "",
                                   checkLibraryForEach);

        // A source typed Object or by a type parameter that is no array and no
        // Iterable, and an iterator() that returns null (MYT-748 follow-up).
        addOutputVerificationTest("MYT-748 ForEach Over An Untyped Source Raises Exceptions",
                                  passPath + "forEachUntypedSourceErrors.mt");
        addMtcRoundTripTest("MYT-748 ForEach Over An Untyped Source Raises Exceptions (.mtc)",
                            passPath + "forEachUntypedSourceErrors.mt");
        addTestFromFile("MYT-748 ForEach Over An Untyped Element That Is No Iterable",
                        errorPath + "forEachUntypedElementNotIterable.mt",
                        TestType::ERROR_EXPECTED,
                        "Cannot iterate over Int: it is neither an array nor an Iterable");
    }
}

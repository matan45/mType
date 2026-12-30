#include "JsonTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include "../../gc/GC.hpp"
#include "../../services/ScriptAPI.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        // MYT-662: `function`(n) drops at least `perCall` * n deserialized
        // objects in reference cycles; the collector must find them.
        void requireCollected(services::ScriptAPI& api, const std::string& function, size_t perCall)
        {
            constexpr int64_t CALLS = 200;
            const size_t before = gc::GC::getStats()->objectsCollected.load();
            api.callFunction(function, { value::Value(CALLS) });
            if (!gc::GC::forceCollect()) throw std::runtime_error("the collection did not run");
            const size_t collected = gc::GC::getStats()->objectsCollected.load() - before;
            // The last call's object may still be held by a register or slot.
            const size_t wanted = perCall * (static_cast<size_t>(CALLS) - 1);
            if (collected < wanted)
            {
                throw std::runtime_error(function + ": expected at least " + std::to_string(wanted) +
                                         " collected objects, got " + std::to_string(collected));
            }
        }
    }

    void JsonTestSuite::setupTests()
    {
        // === SERIALIZATION TESTS ===

        addOutputVerificationTest("Serialize Primitives",
                        passPath + "serializePrimitives.mt");
        addOutputVerificationTest("Serialize Object",
                        passPath + "serializeObject.mt");
        addOutputVerificationTest("Serialize Nested Objects",
                        passPath + "serializeNested.mt");
        addOutputVerificationTest("Serialize Arrays",
                        passPath + "serializeArray.mt");
        addOutputVerificationTest("Serialize Generics",
                        passPath + "serializeGenerics.mt");
        addOutputVerificationTest("Serialize Static Fields",
                        passPath + "serializeStatic.mt");

        // === DESERIALIZATION TESTS ===

        addOutputVerificationTest("Deserialize Object",
                        passPath + "deserializeObject.mt");
        addOutputVerificationTest("Deserialize Nested Objects",
                        passPath + "deserializeNested.mt");
        addOutputVerificationTest("Deserialize Arrays",
                        passPath + "deserializeArray.mt");
        addOutputVerificationTest("Null Fields",
                        passPath + "nullFields.mt");
        addOutputVerificationTest("Subclass Deserialization",
                        passPath + "subclass.mt");

        // === ROUNDTRIP TESTS ===

        addOutputVerificationTest("Roundtrip",
                        passPath + "roundTrip.mt");
        addOutputVerificationTest("File I/O",
                        passPath + "fileIO.mt");

        // === COLLECTION TESTS ===

        addOutputVerificationTest("Serialize ArrayList",
                        passPath + "serializeArrayList.mt");
        addOutputVerificationTest("Serialize LinkedList",
                        passPath + "serializeLinkedList.mt");
        addOutputVerificationTest("Serialize Stack",
                        passPath + "serializeStack.mt");
        addOutputVerificationTest("Serialize ArrayQueue",
                        passPath + "serializeQueue.mt");
        addOutputVerificationTest("Serialize HashMap",
                        passPath + "serializeHashMap.mt");
        addOutputVerificationTest("Serialize HashSet",
                        passPath + "serializeHashSet.mt");

        // === FORMAT TEST ===

        addOutputVerificationTest("Format JSON",
                        passPath + "format.mt");

        // === ERROR TESTS ===

        addTestFromFile("Invalid JSON",
                        errorPath + "invalidJson.mt",
                        TestType::ERROR_EXPECTED);
        addTestFromFile("Unknown Class",
                        errorPath + "unknownClass.mt",
                        TestType::ERROR_EXPECTED,
                        "Unknown class 'NonExistentClass'");
        addTestFromFile("Empty JSON",
                        errorPath + "emptyJson.mt",
                        TestType::ERROR_EXPECTED);

        addTestFromFile("Truncated JSON",
                        errorPath + "truncatedJson.mt",
                        TestType::ERROR_EXPECTED,
                        "JSON parse error");

        // === ROUND-TRIP EDGE CASES ===
        addOutputVerificationTest("Deep Nesting Round Trip (50 levels)",
                                  passPath + "jsonDeepNestingRoundTrip.mt");

        addOutputVerificationTest("Unicode And Escapes Round Trip",
                                  passPath + "jsonUnicodeRoundTrip.mt");

        // === MYT-559: FIELD TABLES FROM reflection::MemberLookup ===
        // Written green against the deserializer's own parent walk; they pin
        // the behaviour MYT-559 keeps (access ignored, every level of the
        // chain, statics of the class itself).
        addOutputVerificationTest("MYT-559 Private And Protected Inherited Fields",
                                  passPath + "deserializePrivateInherited.mt");
        addOutputVerificationTest("MYT-559 Three Levels Of Fields",
                                  passPath + "deserializeMultiLevel.mt");
        addOutputVerificationTest("MYT-559 Redeclared Field Name",
                                  passPath + "deserializeShadowedField.mt");
        addOutputVerificationTest("MYT-559 Static Fields Of The Class Itself",
                                  passPath + "deserializeStatic.mt");
        addOutputVerificationTest("MYT-559 Generic Field Binding",
                                  passPath + "deserializeGenericField.mt");
        addOutputVerificationTest("MYT-559 Value Class Nested And Top Level",
                                  passPath + "deserializeValueClass.mt");
        addOutputVerificationTest("MYT-559 No Constructor Runs",
                                  passPath + "deserializeNoConstructor.mt");
        addOutputVerificationTest("MYT-661 Redeclared Field Of Another Type",
                                  passPath + "deserializeShadowedFieldTypes.mt");
        setupMyt661And662Tests();
        setupFieldTypeTests();

        // === CANARIES (MYT-388: DESERIALIZATION IGNORES FIELD TYPES) ===
        // JsonDeserializer sets fields directly from the parsed value without
        // checking the declared type — a JSON string lands intact in an
        // int-typed field and no error fires. This ERROR_EXPECTED test fails
        // today (nothing throws) and stays failing until MYT-388 lands
        // (memory: feedback_keep_failing_canary_tests).
        addTestFromFile("CANARY Type Mismatch Raises Error",
                        errorPath + "typeMismatchJson.mt",
                        TestType::ERROR_EXPECTED,
                        "JSON deserialization type mismatch");
    }

    void JsonTestSuite::setupFieldTypeTests()
    {
        // === ARRAYS CARRY THEIR ELEMENT TYPE ===
        addOutputVerificationTest("Array Element Types", passPath + "jsonArrayElementTypes.mt");
        addMtcRoundTripTest("Array Element Types (.mtc)", passPath + "jsonArrayElementTypes.mt");
        addTestFromFile("Top Level Array Element", errorPath + "jsonTopLevelArrayElement.mt",
                        TestType::ERROR_EXPECTED, "type mismatch: expected int, got string");

        // === ARRAYS OF ARRAYS ===
        addOutputVerificationTest("Nested Arrays", passPath + "jsonNestedArrays.mt");
        addMtcRoundTripTest("Nested Arrays (.mtc)", passPath + "jsonNestedArrays.mt");
        addTestFromFile("Nested Array Element", errorPath + "jsonNestedArrayElement.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'cells': expected int[], got int");

        // === A FIELD'S DECLARED TYPE ARGUMENTS ===
        addOutputVerificationTest("Declared Type Arguments", passPath + "jsonDeclaredTypeArguments.mt");
        addMtcRoundTripTest("Declared Type Arguments (.mtc)", passPath + "jsonDeclaredTypeArguments.mt");

        // === "__type" MUST FIT THE DECLARED TYPE ===
        addOutputVerificationTest("Type Fits Field", passPath + "jsonTypeFitsField.mt");
        addTestFromFile("Type Of Another Class", errorPath + "jsonTypeOfOtherClass.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'item': expected Item, got Cat");
        addTestFromFile("Type Of Another Collection", errorPath + "jsonTypeOfOtherCollection.mt",
                        TestType::ERROR_EXPECTED, "type mismatch for field 'items': expected List, got HashSet");

        // === AN INT TAKES A WHOLE NUMBER IN ITS RANGE ===
        addOutputVerificationTest("Integer Range", passPath + "jsonIntegerRange.mt");
        addTestFromFile("Float Into Int", errorPath + "jsonFloatIntoInt.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'n': expected int, got float 3.7");
        addTestFromFile("Integer Too Large", errorPath + "jsonIntegerTooLarge.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'n': expected int, got float 9.22337203685478e+18");
        addTestFromFile("Integer Too Small", errorPath + "jsonIntegerTooSmall.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'n': expected int, got float -1e+30");
        addTestFromFile("Float In Int Array", errorPath + "jsonFloatInIntArray.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'list': expected int, got float 2.5");
        addTestFromFile("Float Into Box", errorPath + "jsonFloatIntoBox.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'box': expected Int, got float 3.7");
        addTestFromFile("Float In List", errorPath + "jsonFloatInList.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'items': expected Int, got float 7.5");
        addTestFromFile("Number Too Large", errorPath + "jsonNumberTooLarge.mt", TestType::ERROR_EXPECTED,
                        "JSON parse error at position 5: Number too large");

        // === ERRORS ARE EXCEPTIONS A SCRIPT CAN CATCH ===
        addOutputVerificationTest("Errors Are Catchable", passPath + "jsonErrorsAreCatchable.mt");
        addMtcRoundTripTest("Errors Are Catchable (.mtc)", passPath + "jsonErrorsAreCatchable.mt");
        addOutputVerificationTest("Unicode Escapes", passPath + "jsonUnicodeEscapes.mt");
        addOutputVerificationTest("Keys With Values Of Another Type", passPath + "jsonWrongKeys.mt");
        addTestFromFile("Type Key Not A String", errorPath + "jsonTypeKeyNotString.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for key '__type' of field 'item': expected string, got int");
    }

    void JsonTestSuite::setupMyt661And662Tests()
    {
        // === MYT-661: A REDECLARED FIELD NAME SETS THE NEAREST DECLARATION ===
        addOutputVerificationTest("MYT-661 Static Hides Inherited", passPath + "myt661StaticHidesInherited.mt");
        addOutputVerificationTest("MYT-661 Three Levels", passPath + "myt661ThreeLevels.mt");
        addOutputVerificationTest("MYT-661 Generic Parent Field", passPath + "myt661GenericParentField.mt");

        // === MYT-662: DEFAULTS FOR OMITTED FIELDS, NULL, BOXES, STATICS ===
        addOutputVerificationTest("MYT-662 Omitted Defaults", passPath + "myt662OmittedDefaults.mt");
        addMtcRoundTripTest("MYT-662 Omitted Defaults (.mtc)", passPath + "myt662OmittedDefaults.mt");
        addOutputVerificationTest("MYT-662 Omitted Arithmetic Hot Loop",
                                  passPath + "myt662OmittedArithmeticHotLoop.mt");
        addOutputVerificationTest("MYT-662 Omitted Value Class", passPath + "myt662OmittedValueClass.mt");
        addOutputVerificationTest("MYT-662 Omitted Inherited", passPath + "myt662OmittedInherited.mt");
        addOutputVerificationTest("MYT-662 Collection Without Elements",
                                  passPath + "myt662CollectionWithoutElements.mt");
        addOutputVerificationTest("Hash Collections Of Objects", passPath + "hashCollectionsOfObjects.mt");
        addMtcRoundTripTest("Hash Collections Of Objects (.mtc)", passPath + "hashCollectionsOfObjects.mt");
        addOutputVerificationTest("MYT-662 Boxed From Scalar", passPath + "myt662BoxedFromScalar.mt");
        addOutputVerificationTest("MYT-662 Array Element Types", passPath + "myt662ArrayElementTypes.mt");
        addOutputVerificationTest("MYT-662 Static Final Kept", passPath + "myt662StaticFinalKept.mt");
        addTestFromFile("MYT-662 Null Into Int", errorPath + "myt662NullIntoInt.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'count': expected int, got null");
        addTestFromFile("MYT-662 Null Into String", errorPath + "myt662NullIntoString.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'name': expected string, got null");
        addTestFromFile("MYT-662 Null In String Array", errorPath + "myt662NullInStringArray.mt",
                        TestType::ERROR_EXPECTED, "type mismatch for field 'tags': expected string, got null");
        addTestFromFile("MYT-662 Null In Int Array", errorPath + "myt662NullInIntArray.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for field 'counts': expected int, got null");
        addTestFromFile("MYT-662 String In Int Array", errorPath + "myt662StringInIntArray.mt",
                        TestType::ERROR_EXPECTED, "type mismatch for field 'counts': expected int, got string");
        addTestFromFile("MYT-662 Null Into Static", errorPath + "myt662NullIntoStatic.mt", TestType::ERROR_EXPECTED,
                        "type mismatch for static field 'total': expected int, got null");
        addTestFromFile("MYT-662 Abstract Class", errorPath + "myt662AbstractClass.mt", TestType::ERROR_EXPECTED,
                        "Cannot deserialize abstract class 'Record'");

        const std::string bootstrap = "mType/tests/testFiles/json/myt662_gc_bootstrap.mt";
        addCallbackTest("MYT-662 Cycles Of Deserialized Objects Are Collected", bootstrap,
                        [](services::ScriptAPI& api) { requireCollected(api, "selfCycles", 1); });
        addCallbackTest("MYT-662 Dropped Deserialized Linked Lists Are Collected", bootstrap,
                        [](services::ScriptAPI& api) { requireCollected(api, "linkedLists", 3); });
    }
}

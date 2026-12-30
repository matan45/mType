#include "NonNullSlotTestSuite.hpp"

namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        std::string assigned(const std::string& type)
        {
            return "Cannot assign nullable value to non-nullable type '" + type + "'";
        }

        std::string returned(const std::string& type)
        {
            return "Cannot return nullable value from function with non-nullable return type '" + type + "'";
        }

        std::string passed(const std::string& callee, const std::string& type)
        {
            return "Cannot pass nullable value to non-nullable parameter 1 of '" + callee + "'. Parameter type is '" +
                type + "'";
        }

        // The error stands at the null itself: "7:15".
        std::string nullAt(const std::string& file, const std::string& place, const std::string& type)
        {
            return file + ":" + place + ": Cannot assign null to non-nullable type '" + type + "'";
        }

        std::string unassigned(const std::string& name, const std::string& type)
        {
            return "Variable '" + name + "' of type '" + type + "' is read before it is assigned";
        }
    }

    void NonNullSlotTestSuite::addError(const std::string& name, const std::string& file, const std::string& message)
    {
        addTestFromFile("MYT-735 " + name, errorPath + file, TestType::ERROR_EXPECTED, message);
    }

    void NonNullSlotTestSuite::addAllowed(const std::string& name, const std::string& file)
    {
        addOutputVerificationTest("MYT-735 " + name, passPath + file);
        addMtcRoundTripTest("MYT-735 " + name + " (.mtc)", passPath + file);
    }

    void NonNullSlotTestSuite::setupTests()
    {
        addConditionalTests();
        addUnassignedTests();
        addFieldTests();
        addInterfaceTests();
        addForEachTests();
        addCastTests();
        addLambdaTests();
    }

    // A conditional expression with a null arm is nullable.
    void NonNullSlotTestSuite::addConditionalTests()
    {
        addError("Conditional: Null Arm Into A Variable", "myt735TernaryNullArm.mt",
                 nullAt("myt735TernaryNullArm.mt", "7:15", "Apple"));
        addError("Conditional: Nullable Arm Into A Variable", "myt735TernaryNullableArm.mt",
                 assigned("Apple"));
        addError("Conditional: Null In A Nested Conditional", "myt735TernaryNestedNull.mt",
                 nullAt("myt735TernaryNestedNull.mt", "7:60", "Apple"));
        addError("Conditional: As An Argument", "myt735TernaryArgument.mt",
                 passed("weigh", "Apple"));
        addError("Conditional: As A Constructor Argument", "myt735TernaryConstructorArgument.mt",
                 "Cannot pass nullable value to non-nullable constructor parameter 1");
        addError("Conditional: As A Return Value", "myt735TernaryReturn.mt",
                 returned("Apple"));
        addError("Conditional: Into A Field", "myt735TernaryFieldStore.mt",
                 nullAt("myt735TernaryFieldStore.mt", "9:11", "Apple"));
        addError("Conditional: A Null Arm Beside An Array", "myt735TernaryArray.mt",
                 nullAt("myt735TernaryArray.mt", "3:17", "int[]"));
        addError("Conditional: A Field Of It", "myt735TernaryMember.mt",
                 "Cannot access field 'grams' on nullable receiver");
        addAllowed("Narrowed And Nullable-Target Conditionals", "myt735ConditionalAllowed.mt");
    }

    // A variable is assigned before it is read.
    void NonNullSlotTestSuite::addUnassignedTests()
    {
        addError("Unassigned: Never Assigned", "myt735ReadUnassigned.mt",
                 unassigned("a", "Apple"));
        addError("Unassigned: Top-Level Code", "myt735ReadUnassignedGlobal.mt",
                 unassigned("a", "Apple"));
        addError("Unassigned: One Branch Misses It", "myt735ReadUnassignedBranch.mt",
                 unassigned("a", "Apple"));
        addError("Unassigned: The Loop May Not Run", "myt735ReadUnassignedLoop.mt",
                 unassigned("row", "int[]"));
        addError("Unassigned: A Break Comes First", "myt735ReadUnassignedBreak.mt",
                 unassigned("a", "Apple"));
        addError("Unassigned: No Default Case", "myt735ReadUnassignedSwitch.mt",
                 unassigned("a", "Apple"));
        addError("Unassigned: A Match Arm Misses It", "myt735ReadUnassignedMatch.mt",
                 unassigned("a", "Apple"));
        addError("Unassigned: The Catch Misses It", "myt735ReadUnassignedCatch.mt",
                 unassigned("a", "Apple"));
        addError("Unassigned: Finally Runs Before It", "myt735ReadUnassignedFinally.mt",
                 unassigned("a", "Apple"));
        addError("Unassigned: The Right Side Is Skipped", "myt735ReadUnassignedShortCircuit.mt",
                 unassigned("a", "Apple"));
        addError("Unassigned: A Lambda, Never Assigned", "myt735ReadUnassignedLambda.mt",
                 unassigned("a", "Apple"));
        addAllowed("Assigned On Every Path", "myt735AssignedBeforeRead.mt");
    }

    // A field of a non-null type argument takes no null.
    void NonNullSlotTestSuite::addFieldTests()
    {
        addError("Field Of A Bound Receiver: Literal Null", "myt735BoundReceiverNull.mt",
                 "Cannot assign null to non-nullable type 'Apple'");
        addError("Field Of A Bound Receiver: Nullable Variable", "myt735BoundReceiverNullable.mt",
                 assigned("Apple"));
        addError("Field Of A Bound Receiver: Conditional Expression", "myt735BoundReceiverConditional.mt",
                 nullAt("myt735BoundReceiverConditional.mt", "12:11", "Apple"));
    }

    // An interface parameter of a non-null type argument takes no null.
    void NonNullSlotTestSuite::addInterfaceTests()
    {
        addError("Interface Argument: Literal Null", "myt735InterfaceArgumentNull.mt",
                 passed("take", "Apple"));
        addError("Interface Argument: Nullable Variable", "myt735InterfaceArgumentNullable.mt",
                 passed("take", "Apple"));
        addError("Interface Argument: List.add", "myt735ListAddNull.mt",
                 passed("add", "Int"));
        addError("Interface Argument: Map.put", "myt735MapPutNullKey.mt",
                 passed("put", "String"));
        addError("Interface Argument: Deque.push", "myt735DequePushNull.mt",
                 passed("push", "Int"));
        addAllowed("Null Through A Nullable Type Argument", "myt735NullThroughNullableReceiver.mt");
    }

    // Nullable elements need a nullable loop variable.
    void NonNullSlotTestSuite::addForEachTests()
    {
        addError("For-Each: An Iterable", "myt735ForEachNullableIterable.mt",
                 assigned("Apple"));
        addError("For-Each: A List", "myt735ForEachNullableList.mt",
                 assigned("Apple"));
        addAllowed("Nullable Loop Variables", "myt735ForEachNullableElement.mt");
    }

    // A cast does not drop the `?`.
    void NonNullSlotTestSuite::addCastTests()
    {
        addError("Cast: Nullable Variable", "myt735CastNullable.mt",
                 assigned("Apple"));
        addError("Cast: To A Subclass", "myt735CastNullableDown.mt",
                 returned("Red"));
        addError("Cast: As An Argument", "myt735CastNullableArgument.mt",
                 passed("weigh", "Apple"));
        addError("Cast: To A Class With A One-Letter Name", "myt735CastNullableOneLetterClass.mt",
                 passed("weigh", "A"));
        addError("Cast: A Field Of It", "myt735CastNullableMember.mt",
                 "Cannot access field 'grams' on nullable receiver");
        addAllowed("Casts Of Narrowed Values And To Nullable Targets", "myt735CastKeepsNullable.mt");
    }

    // A lambda gives no null where the method returns a non-null type.
    void NonNullSlotTestSuite::addLambdaTests()
    {
        addError("Lambda Result: Expression Body", "myt735LambdaNull.mt",
                 returned("Apple"));
        addError("Lambda Result: Block Body", "myt735LambdaNullBlock.mt",
                 returned("Apple"));
        addError("Lambda Result: Nullable Variable", "myt735LambdaNullable.mt",
                 returned("Apple"));
        addError("Lambda Result: A Path Without A Return", "myt735LambdaNoReturn.mt",
                 "Lambda for 'make' must return a value of type 'Apple'");
        addError("Lambda Result: Through A Type Argument", "myt735LambdaNullTypeArgument.mt",
                 returned("String"));
        addError("Lambda Result: As A Method Argument", "myt735LambdaNullArgument.mt",
                 returned("Apple"));
        addError("Lambda Result: Map.computeIfAbsent", "myt735ComputeIfAbsentNull.mt",
                 returned("Int"));
        addAllowed("Lambdas Of Nullable Results", "myt735LambdaNullableResult.mt");
    }
}

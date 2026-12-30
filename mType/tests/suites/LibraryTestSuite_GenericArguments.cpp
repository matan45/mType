#include "LibraryTestSuite.hpp"
#include <stdexcept>
#include <string>
#include "../testFramework/LibraryStubConsumer.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"

// Generic library classes seen from a program compiled against the .mtcLib:
// type arguments in overrides (MYT-732), nullable type arguments (MYT-727),
// members Lombok generates (MYT-728), bounds (MYT-731, MYT-740). Calls of the
// library's functions (MYT-744) and of its constructors through super(...).
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        const std::string kLibrary = "mType/tests/testFiles/library/pass/genericArgumentsLibrary.mt";
        const std::string kConsumers = "mType/tests/testFiles/library/consumers/genericArguments/";

        // `expectedError` is a part of the message, or "" for a program that compiles.
        void requireOutcome(const std::string& consumer, const std::string& expectedError)
        {
            const std::string error = compileAgainstStubs(compiledLibrary(kLibrary), kConsumers + consumer);
            const bool asExpected =
                expectedError.empty() ? error.empty() : error.find(expectedError) != std::string::npos;
            if (!asExpected)
            {
                throw std::runtime_error(consumer + ": expected " +
                                         (expectedError.empty() ? "no error" : "'" + expectedError + "'") +
                                         ", got '" + error + "'");
            }
        }
    }

    void LibraryTestSuite::setupGenericArgumentTests()
    {
        const auto add = [this](const std::string& name, const std::string& consumer, const std::string& expectedError) {
            addCallbackTest(name, "", [consumer, expectedError](services::ScriptAPI&) {
                requireOutcome(consumer, expectedError);
            });
        };

        add("MYT-732 Overrides of a library class's generic methods", "overrideForms.mt", "");
        add("MYT-732 Override of a library method with another type argument", "overrideMismatch.mt",
            "Method parameter type invariance violation in class 'Sub': method 'take'");
        add("MYT-732 Final library method overridden through a type parameter", "overrideFinal.mt",
            "Cannot override final method 'keep' from class 'LibTray' in class 'Sub'");
        add("MYT-732 Override of a library method returns an unrelated class", "overrideReturn.mt",
            "has return type 'Bag<Pear>' but parent method has return type 'Bag<Apple>'");

        add("MYT-727 Null through a library class with a nullable type argument", "nullableBinding.mt", "");
        add("MYT-727 Nullable result of a library method is checked", "nullableUnchecked.mt",
            "Cannot access field 'grams' on nullable receiver");
        add("MYT-727 Null to a library class with a non-null type argument", "nullToNonNull.mt",
            "Cannot pass nullable value to non-nullable parameter 1 of 'set'");

        add("MYT-728 Generated members of a generic library class", "lombokGeneric.mt", "");
        add("MYT-728 Generated constructor of a library class checks its arguments", "lombokGenericMismatch.mt",
            "expects Apple but got Pear");

        add("MYT-731 Bound of a library class satisfied", "boundSatisfied.mt", "");
        add("MYT-731 Bound of a library class violated", "boundViolated.mt",
            "Type argument 'Apple' of 'LibBounded<Apple>' does not satisfy 'T extends LibNamed'");
        add("MYT-740 Several bounds of a library type parameter", "severalBounds.mt", "");
        add("MYT-740 Second bound of a library class violated", "severalBoundsViolated.mt",
            "Type argument 'Label' of 'LibBoth<Label>' does not satisfy 'T extends LibSized'");
        add("MYT-740 Wrong number of type arguments for a library class", "typeArgumentCount.mt",
            "Class 'LibBounded' expects 1 type argument(s) but 2 provided");

        add("MYT-744 Lambdas for a library interface that returns a Promise", "promiseLambda.mt", "");
        add("MYT-744 Lambda without a Promise for a library interface", "promiseLambdaMismatch.mt",
            "expected Promise<Apple> but got Apple");

        add("MYT-744 Calls of library functions", "functionCalls.mt", "");
        add("MYT-744 Wrong argument for a library function", "functionArgument.mt",
            "Function 'libGrams' parameter 1 expects Apple but got Pear");
        add("MYT-744 Wrong number of arguments for a library function", "functionArgumentCount.mt",
            "no matching overload for call to 'libGrams'");
        add("MYT-744 Null for a library function", "functionNullArgument.mt",
            "Cannot pass nullable value to non-nullable parameter 1 of 'libGrams'");
        add("MYT-744 Lambda with another parameter count for a library function", "functionLambdaCount.mt",
            "Lambda parameter count mismatch for interface 'LibGrower'");
        add("MYT-744 Lambda with a wrong result for a library function", "functionLambdaResult.mt",
            "cannot assign Pear to Apple");
        add("MYT-744 Result of a generic library function", "functionResult.mt",
            "cannot assign Apple to Pear");
        add("MYT-744 Type arguments of a library function", "functionTypeArguments.mt",
            "expects LibHolder<Apple> but got LibHolder<Pear>");

        add("MYT-43 Bounds of library functions and methods satisfied", "callBounds.mt", "");
        add("MYT-43 Bound of a library function violated", "callBoundFunction.mt",
            "Type argument 'Named' of function 'libDescribe' does not satisfy 'T extends LibSized'");
        add("MYT-43 Bound of a library class's method violated", "callBoundMethod.mt",
            "Type argument 'Named' of method 'join' does not satisfy 'U extends LibSized'");
        add("MYT-43 Bound of a library interface's method violated", "callBoundInterface.mt",
            "Type argument 'Apple' of method 'hold' does not satisfy 'T extends LibNamed'");
        add("MYT-752 Result of a library interface's generic method", "interfaceCallResult.mt",
            "Type parameter 'T' inferred as 'Named' from arguments but expected type suggests 'Both'");

        add("Constructors that call a library class's constructor", "superCalls.mt", "");
        add("Constructor without a call of a library class's constructor", "superMissing.mt",
            "The constructor of 'Sub' needs ': super(...)' after its parameters: 'LibHolder' has no constructor");
        add("Class without a constructor below a library class that needs arguments", "superNoConstructor.mt",
            "Class 'Sub' needs a constructor with ': super(...)': 'LibHolder' has no constructor");
    }
}

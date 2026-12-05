#include "LibraryTestSuite.hpp"
#include <stdexcept>
#include <string>
#include <vector>
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/ClassRegistry.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"

// MYT-613 (item 5): state that every ScriptInterpreter of a process shares.
// A host may run several interpreters, one after another or at once; what one
// leaves in a process-wide cache must not reach the next.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        const char* const kBoxes = "mType/tests/testFiles/library/pass/myt613BoxesOfStoreBackedSets.mt";

        // The class definition of a box, in either form a box takes.
        const runtimeTypes::klass::ClassDefinition* classOf(const value::Value& box)
        {
            if (value::isValueObject(box))
            {
                const auto object = value::asValueObject(box);
                return object ? object->getClassDefinition().get() : nullptr;
            }
            if (value::isAnyObject(box))
            {
                const auto* object = value::asObjectInstanceRaw(box);
                return object ? object->getClassDefinitionRaw() : nullptr;
            }
            return nullptr;
        }

        // `function` returns a key read back from a store-backed set: a box
        // from the process-wide box caches. It must be of `className` as this
        // interpreter registered it.
        void requireOwnClass(ScriptInterpreter& interpreter, const std::string& function,
                             const std::string& className, const std::string& which,
                             std::vector<std::string>& failures)
        {
            const value::Value box = interpreter.callFunction(function);
            const auto registered = interpreter.getEnvironment()->getClassRegistry()->findClass(className);
            if (!registered)
            {
                failures.push_back(which + ": class " + className + " is not registered");
            }
            else if (classOf(box) != registered.get())
            {
                failures.push_back(which + ": " + function + "() returned a " + className +
                                   " of another interpreter's class definition");
            }
        }

        void checkBoxesBelongToTheirInterpreter()
        {
            std::vector<std::string> failures;
            for (const char* which : {"first interpreter", "second interpreter"})
            {
                ScriptInterpreter interpreter;
                interpreter.parseAndRegisterClasses(kBoxes);
                requireOwnClass(interpreter, "intKey", "Int", which, failures);
                requireOwnClass(interpreter, "boolKey", "Bool", which, failures);
                requireOwnClass(interpreter, "floatKey", "Float", which, failures);
                requireOwnClass(interpreter, "stringKey", "String", which, failures);
                requireOwnClass(interpreter, "emptyStringKey", "String", which, failures);
            }
            if (failures.empty())
            {
                return;
            }
            std::string message = "MYT-613: a cached box must have the class of the interpreter that asked for it:";
            for (const auto& failure : failures)
            {
                message += "\n  - " + failure;
            }
            throw std::runtime_error(message);
        }
    }

    void LibraryTestSuite::setupProcessStateTests()
    {
        // The Int / Bool / Float / String box caches are process-wide and
        // were filled by whichever interpreter asked first: every later
        // interpreter (and a host's program after a reload) got boxes of the
        // first one's class definitions.
        addCallbackTest("MYT-613 a cached box has the class of its own interpreter",
            "",
            [](ScriptAPI&) { checkBoxesBelongToTheirInterpreter(); });
    }
}

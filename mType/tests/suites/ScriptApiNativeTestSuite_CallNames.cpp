#include "ScriptApiNativeTestSuite.hpp"

#include "../../services/ScriptAPI.hpp"
#include "../../value/ValueShim.hpp"

#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

// MYT-750: a host names a method or function. The name alone is enough as long
// as one takes that many arguments; the parameter types follow it otherwise
// ("put/Apple"). It used to run the first of them, or the last.
namespace tests::testSuite
{
    using services::ScriptAPI;
    using value::Value;

    namespace
    {
        const Value kOne(int64_t{1});
        const Value kText(std::string("x"));

        std::string textOf(const Value& result)
        {
            return std::string(value::asStringView(result));
        }

        void requireResult(const std::string& expected, const Value& result, const std::string& call)
        {
            if (textOf(result) != expected)
            {
                throw std::runtime_error(call + ": expected '" + expected + "', got '" + textOf(result) + "'");
            }
        }

        void requireError(const std::string& expected, const std::function<void()>& call)
        {
            try
            {
                call();
            }
            catch (const std::exception& error)
            {
                if (std::string(error.what()).find(expected) == std::string::npos)
                {
                    throw std::runtime_error("expected '" + expected + "', got: " + error.what());
                }
                return;
            }
            throw std::runtime_error("no error: " + expected);
        }

        void checkMethods(ScriptAPI& api)
        {
            const Value apple = api.callFunction("newApple");
            const Value bag = api.callFunction("newBag");
            const Value bigBag = api.callFunction("newBigBag");
            requireResult("Apple", api.callMethod(bag, "put/Apple", {apple}), "put/Apple");
            requireResult("big Apple", api.callMethod(bigBag, "put/Apple", {apple}), "put/Apple of BigBag");
            requireResult("big Apple", api.callMethod(bigBag, "Bag::put/Apple", {apple}), "Bag::put/Apple");
            requireResult("int", api.callMethod(bigBag, "put/int", {kOne}), "put/int");
            requireResult("kept", api.callMethod(bag, "keep", {apple}), "keep");
            for (const auto& object : {bag, bigBag})
            {
                requireError("Method name 'put' is ambiguous", [&] { api.callMethod(object, "put", {apple}); });
            }
            requireError("'put/int', 'put/string', 'put/Apple'. Give the parameter types with the name",
                         [&] { api.callMethod(bag, "put", {kOne}); });
            requireError("put", [&] { api.callMethod(bag, "put/float", {kOne}); });
            requireError("put", [&] { api.callMethod(bag, "put", {kOne, kOne}); });
        }

        void checkStaticMethods(ScriptAPI& api)
        {
            requireResult("made of int", api.callStaticMethod("Bag", "make/int", {kOne}), "make/int");
            requireResult("made of string", api.callStaticMethod("Bag", "make/string", {kText}), "make/string");
            requireResult("only x", api.callStaticMethod("Bag", "only", {kText}), "only");
            requireError("Method name 'make' is ambiguous: class 'Bag' has 'make/int', 'make/string'",
                         [&] { api.callStaticMethod("Bag", "make", {kOne}); });
        }

        void checkFunctions(ScriptAPI& api)
        {
            requireResult("int", api.callFunction("scale/int", {kOne}), "scale/int");
            requireResult("string", api.callFunction("scale/string", {kText}), "scale/string");
            requireResult("two", api.callFunction("scale", {kOne, kOne}), "scale");
            requireResult("single", api.callFunction("single", {kOne}), "single");
            requireError("Function name 'scale' is ambiguous: there are 'scale/int', 'scale/string'",
                         [&] { api.callFunction("scale", {kOne}); });
            requireError("Function 'single' takes 1 argument(s) but got 0", [&] { api.callFunction("single"); });
            requireError("noSuchFunction", [&] { api.callFunction("noSuchFunction"); });
        }

        // The `?` of a parameter may be written or left out.
        void checkNullableParameters(ScriptAPI& api)
        {
            const Value none(nullptr);
            const Value bag = api.callFunction("newBag");
            const Value apples = api.callFunction("newApples");
            for (const std::string type : {"Apple", "Apple?"})
            {
                requireResult("held", api.callMethod(bag, "hold/" + type, {none}), "hold/" + type);
                requireResult("washed", api.callStaticMethod("Bag", "wash/" + type + "[]", {apples}), "wash/" + type);
                requireResult("peeled", api.callFunction("peel/" + type, {none}), "peel/" + type);
            }
        }

        void checkConstructors(ScriptAPI& api)
        {
            const Value none(nullptr);
            const auto kindOf = [&api](const std::string& type, const Value& argument) {
                return api.callMethod(api.createObject(type, {argument}), "kind");
            };
            requireResult("int", kindOf("Crate", kOne), "Crate of an int");
            requireResult("Apple", kindOf("Crate", api.callFunction("newApple")), "Crate of an Apple");
            requireResult("Bag", kindOf("Crate", api.callFunction("newBigBag")), "Crate of a BigBag");
            requireResult("Named", kindOf("Crate", api.createObject("Label")), "Crate of a Label");
            requireResult("Bag", kindOf("Crate/Bag", none), "Crate/Bag of null");
            requireResult("Apple", kindOf("Crate/Apple?", none), "Crate/Apple? of null");
            requireError("Several constructors of 'Crate' fit these arguments equally well: 'Crate/Apple', "
                         "'Crate/Bag'. Give the parameter types with the class",
                         [&] { api.createObject("Crate", {none}); });
            requireError("Crate", [&] { api.createObject("Crate/float", {kOne}); });
            requireError("Crate", [&] { api.createObject("Crate", {kOne, kOne}); });
            requireError("NoSuchClass", [&] { api.createObject("NoSuchClass/int", {kOne}); });
        }
    }

    void ScriptApiNativeTestSuite::setupCallNameTests()
    {
        const std::string script = "mType/tests/testFiles/scriptapi/callNames.mt";
        addCallbackTest("MYT-750 A host names a method", script, checkMethods);
        addCallbackTest("MYT-750 A host names a static method", script, checkStaticMethods);
        addCallbackTest("MYT-750 A host names a function", script, checkFunctions);
        addCallbackTest("MYT-750 A host names a constructor", script, checkConstructors);
        addCallbackTest("MYT-750 A host names a nullable parameter", script, checkNullableParameters);
    }
}

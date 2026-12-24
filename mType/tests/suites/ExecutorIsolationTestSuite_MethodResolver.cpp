#include "ExecutorIsolationTestSuite.hpp"

#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/runtime/utils/MethodResolver.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// MYT-650: MethodResolver's prefix fallback (the first function named
// "Class::method" or "Class::method/<signature>") is answered by the program's
// method-key index instead of a scan of every function. A native Object method
// (hashCode, toString, equals of a class that declares none) always misses, so
// its cost grew with the size of the program. These tests drive the resolver
// on hand-built programs: no Environment, no VirtualMachine.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptAPI;
    using vm::bytecode::BytecodeProgram;
    using vm::runtime::utils::MethodResolver;

    namespace
    {
        void require(bool cond, const std::string& msg)
        {
            if (!cond)
            {
                throw std::runtime_error(msg);
            }
        }

        void addFunction(BytecodeProgram& program, const std::string& name)
        {
            BytecodeProgram::FunctionMetadata metadata;
            metadata.name = name;
            program.registerFunction(name, metadata);
        }

        void addFillers(BytecodeProgram& program, int count)
        {
            for (int i = 0; i < count; ++i)
            {
                addFunction(program, "Filler::m" + std::to_string(i) + "/int");
            }
        }

        std::string namesCalled(const BytecodeProgram& program, const std::string& callName)
        {
            std::string names;
            for (const auto* function : program.findFunctionsCalled(callName))
            {
                names += (names.empty() ? "" : " ") + function->name;
            }
            return names;
        }

        // The resolution a scan of getFunctions() gave before MYT-650.
        std::string scanFirst(const BytecodeProgram& program, const std::string& prefix)
        {
            for (const auto& [name, metadata] : program.getFunctions())
            {
                if (name.rfind(prefix, 0) == 0 && (name.size() == prefix.size() || name[prefix.size()] == '/'))
                {
                    return name;
                }
            }
            return "";
        }
    }

    void ExecutorIsolationTestSuite::setupMethodResolverTests()
    {
        addCallbackTest("MYT-650 Misses Of A Native Object Method Build The Index Once", "", [](ScriptAPI&) {
            BytecodeProgram program;
            addFillers(program, 300);
            addFunction(program, "Shape::area/int");
            for (int i = 0; i < 1000; ++i)
            {
                auto miss = MethodResolver::resolve("Object::hashCode", "Object", "hashCode", &program, nullptr, 0);
                require(miss.funcMetadata == nullptr, "Object::hashCode has no function");
            }
            require(program.getMethodKeyIndexBuildCount() == 1, "1000 misses built the index once");
        });

        addCallbackTest("MYT-650 Prefix Fallback Finds The Signed Function", "", [](ScriptAPI&) {
            BytecodeProgram program;
            addFillers(program, 20);
            addFunction(program, "String::equals/String");
            auto hit = MethodResolver::resolve("String::equals/object", "String", "equals", &program, nullptr, 0);
            require(hit.funcMetadata == program.getFunction("String::equals/String"), "prefix hit");
            require(hit.qualifiedName == "String::equals/String", "qualified name of the hit");
        });

        addCallbackTest("MYT-650 Method Key Ends At The Signature", "", [](ScriptAPI&) {
            BytecodeProgram program;
            addFunction(program, "Shape::m$static");
            addFunction(program, "Shape::mx/int");
            addFunction(program, "Shape::m2");
            auto miss = MethodResolver::resolve("Shape::m/int", "Shape", "m", &program, nullptr, 0);
            require(miss.funcMetadata == nullptr, "m$static, mx and m2 are not m");
            addFunction(program, "Shape::m");
            auto bare = MethodResolver::resolve("Shape::m/int", "Shape", "m", &program, nullptr, 0);
            require(bare.qualifiedName == "Shape::m", "an unsigned name is its own key");
        });

        addCallbackTest("MYT-650 Registering A Function Rebuilds The Index", "", [](ScriptAPI&) {
            BytecodeProgram program;
            addFillers(program, 10);
            auto before = MethodResolver::resolve("Object::toString", "Object", "toString", &program, nullptr, 0);
            require(before.funcMetadata == nullptr, "no toString yet");
            require(program.getMethodKeyIndexBuildCount() == 1, "built by the first miss");
            addFunction(program, "Object::toString/x");
            auto after = MethodResolver::resolve("Object::toString", "Object", "toString", &program, nullptr, 0);
            require(after.qualifiedName == "Object::toString/x", "the new function is found");
            require(program.getMethodKeyIndexBuildCount() == 2, "rebuilt once after the registration");
        });

        addCallbackTest("MYT-650 Hit In A Loaded Program", "", [](ScriptAPI&) {
            BytecodeProgram main;
            BytecodeProgram libA;
            BytecodeProgram libB;
            addFillers(main, 5);
            addFillers(libA, 5);
            addFunction(libB, "Shape::area/int");
            std::vector<const BytecodeProgram*> loaded{&libA, &libB};
            auto hit = MethodResolver::resolve("Shape::area", "Shape", "area", &main, &loaded, 0);
            require(hit.program == &libB && hit.programIndex == 1, "found in the second loaded program");
            require(hit.qualifiedName == "Shape::area/int", "qualified name in the library");
            auto miss = MethodResolver::resolve("Object::equals", "Object", "equals", &main, &loaded, 0);
            require(miss.funcMetadata == nullptr, "a miss everywhere");
        });

        addCallbackTest("MYT-650 A Cloned Program Answers From Its Own Functions", "", [](ScriptAPI&) {
            BytecodeProgram original;
            addFillers(original, 10);
            addFunction(original, "String::equals/String");
            auto first = MethodResolver::resolve("String::equals/object", "String", "equals", &original, nullptr, 0);
            require(first.funcMetadata == original.getFunction("String::equals/String"), "original hit");
            BytecodeProgram copy = original.clone();
            auto second = MethodResolver::resolve("String::equals/object", "String", "equals", &copy, nullptr, 0);
            require(second.funcMetadata == copy.getFunction("String::equals/String"), "the copy's own entry");
            require(second.funcMetadata != first.funcMetadata, "not the original's entry");
        });

        addCallbackTest("MYT-650 Index Picks What The Old Scan Picked", "", [](ScriptAPI&) {
            BytecodeProgram program;
            addFillers(program, 50);
            const std::vector<std::string> names{
                "Calc::add/int", "Calc::add/float", "Calc::add/string", "Calc::add", "Calc::add/int,int",
                "Calc::addAll/int", "Calc::sub/int", "Box::get", "Box::get/int"};
            for (const auto& name : names)
            {
                addFunction(program, name);
            }
            const std::vector<std::pair<std::string, std::string>> keys{
                {"Calc", "add"}, {"Calc", "addAll"}, {"Calc", "sub"}, {"Box", "get"}, {"Box", "set"}};
            for (const auto& [owner, method] : keys)
            {
                const std::string prefix = owner + "::" + method;
                auto result = MethodResolver::resolve(prefix + "/none", owner, method, &program, nullptr, 0);
                const std::string expected = scanFirst(program, prefix);
                const std::string actual = result.funcMetadata ? result.qualifiedName : "";
                require(actual == expected, prefix + ": index gave '" + actual + "', the scan '" + expected + "'");
            }
        });
        setupCallNameTests();
    }

    // MYT-742: the functions a call can mean, which type inference looks up for
    // every call. It looked at every function of the program.
    void ExecutorIsolationTestSuite::setupCallNameTests()
    {
        addCallbackTest("MYT-742 Functions By Call Name", "", [](ScriptAPI&) {
            BytecodeProgram program;
            addFillers(program, 20);
            for (const char* name : {"f/int", "f", "ff/int", "f/int,int", "Calc::f/int", "Calc::f$static", "f$1"})
            {
                addFunction(program, name);
            }
            require(namesCalled(program, "f") == "f/int f f/int,int", "f: " + namesCalled(program, "f"));
            require(namesCalled(program, "Calc::f") == "Calc::f/int", "Calc::f: " + namesCalled(program, "Calc::f"));
            require(namesCalled(program, "f/int") == "f/int", "a full name means itself");
            require(namesCalled(program, "Filler::m1") == "Filler::m1/int", "one of many");
            require(namesCalled(program, "g").empty() && namesCalled(program, "Calc").empty(), "unknown names");
        });

        addCallbackTest("MYT-742 Functions By Call Name: Registered Again", "", [](ScriptAPI&) {
            BytecodeProgram program;
            addFunction(program, "f/int");
            BytecodeProgram::FunctionMetadata again;
            again.name = "f/int";
            again.returnType = "string";
            program.registerFunction("f/int", again);
            const auto called = program.findFunctionsCalled("f");
            require(called.size() == 1, "listed once");
            require(called[0] == program.getFunction("f/int") && called[0]->returnType == "string", "as registered last");
        });

        addCallbackTest("MYT-742 Functions By Call Name: Copied And Moved Programs", "", [](ScriptAPI&) {
            BytecodeProgram program;
            addFunction(program, "f/int");
            BytecodeProgram copy = program.clone();
            addFunction(copy, "f/string");
            require(copy.findFunctionsCalled("f").at(0) == copy.getFunction("f/int"), "the copy finds its own functions");
            require(namesCalled(copy, "f") == "f/int f/string" && namesCalled(program, "f") == "f/int",
                    "a copy grows by itself");
            const BytecodeProgram moved = std::move(copy);
            require(namesCalled(moved, "f") == "f/int f/string", "a moved program keeps them");
        });
    }
}

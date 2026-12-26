#include "ExecutorIsolationTestSuite.hpp"

#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/runtime/utils/MethodResolver.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// The functions of methods and calls by their names. These tests drive the
// lookups on hand-built programs: no Environment, no VirtualMachine.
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
    }

    void ExecutorIsolationTestSuite::setupMethodResolverTests()
    {
        // MYT-750: a method is found by its full name. Another overload used to
        // take its place.
        addCallbackTest("MYT-750 Only The Method Asked For Is Found", "", [](ScriptAPI&) {
            BytecodeProgram program;
            for (const char* name : {"Bag::put/string", "Bag::put", "Bag::put/int", "Object::hashCode/x"})
            {
                addFunction(program, name);
            }
            const auto hit = MethodResolver::resolve("Bag::put/int", &program, nullptr, 0);
            require(hit.funcMetadata == program.getFunction("Bag::put/int"), "put(int)");
            for (const char* name : {"Bag::put/float", "Bag::pu", "Object::hashCode"})
            {
                require(!MethodResolver::resolve(name, &program, nullptr, 0).funcMetadata, std::string(name) + " has none");
            }
        });

        addCallbackTest("MYT-650 Hit In A Loaded Program", "", [](ScriptAPI&) {
            BytecodeProgram main;
            BytecodeProgram libA;
            BytecodeProgram libB;
            addFillers(main, 5);
            addFunction(libA, "Shape::area/string");
            addFunction(libB, "Shape::area/int");
            std::vector<const BytecodeProgram*> loaded{&libA, nullptr, &libB};
            auto hit = MethodResolver::resolve("Shape::area/int", &main, &loaded, 0);
            require(hit.program == &libB && hit.programIndex == 2, "found in the last loaded program");
            require(hit.funcMetadata == libB.getFunction("Shape::area/int"), "the library's function");
            auto miss = MethodResolver::resolve("Object::equals/Object", &main, &loaded, 0);
            require(miss.funcMetadata == nullptr && miss.program == &main, "a miss everywhere");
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

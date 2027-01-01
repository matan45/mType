#include "AnnotationTestSuite.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include "../testFramework/TempProjects.hpp"
#include "../../project/mtclib/MtcLibSerializer.hpp"
#include "../../services/ScriptInterpreter.hpp"

// MYT-699: a compiler before it took any type for the parameter of the main of
// an @EntryPoint class. What it compiled is refused when it is loaded.
namespace tests::testSuite
{
    using namespace testFramework;
    using project::mtclib::MtcLibSerializer;
    using services::ScriptInterpreter;
    using vm::bytecode::BytecodeProgram;

    namespace
    {
        const std::string kSource = "@EntryPoint\nclass App {\n"
                                    "    public static function main(string[] args): void { }\n}\n";
        const std::string kError = "Class 'App' is marked with @EntryPoint but does not have the required main method";

        // The class of `program`, whose main takes a `type`, as the file of a program.
        BytecodeProgram withMainOf(const BytecodeProgram& program, const std::string& type)
        {
            auto app = program.getClasses().at(0);
            app.staticMethods.at(0).parameterTypes = {type};
            BytecodeProgram changed;
            changed.registerClass(app);
            changed.emit(vm::bytecode::OpCode::RETURN);
            std::stringstream file;
            changed.serialize(file);
            return BytecodeProgram::deserialize(file);
        }

        void loadProgram(const std::string& type)
        {
            TempProjects projects("entry_point");
            ScriptInterpreter interpreter;
            interpreter.loadFromProgram(withMainOf(projects.program(kSource), type), true);
        }

        void loadLibrary(const std::string& type)
        {
            TempProjects projects("entry_point");
            const std::string path = projects.library("AppLib", kSource).string();
            auto library = MtcLibSerializer::readFile(path);
            library.bytecodeProgram = withMainOf(library.bytecodeProgram, type);
            {
                std::ofstream file(path, std::ios::binary);
                MtcLibSerializer::serialize(library, file);
            }
            ScriptInterpreter interpreter;
            interpreter.loadLibrary(path);
        }

        void checkLoads(void (*load)(const std::string& type))
        {
            load("string[]");
            for (const std::string type : {"int", "String[]", "Object"})
            {
                requireRefused("main(" + type + ")", kError, [&] { load(type); });
            }
        }
    }

    void AnnotationTestSuite::setupLoadedEntryPointTests()
    {
        addCallbackTest("EntryPoint main Of Another Type In A .mtc (MYT-699)", "",
                        [](services::ScriptAPI&) { checkLoads(loadProgram); });
        addCallbackTest("EntryPoint main Of Another Type In A .mtcLib (MYT-699)", "",
                        [](services::ScriptAPI&) { checkLoads(loadLibrary); });
    }
}

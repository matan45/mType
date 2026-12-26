#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../../environment/Environment.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptInterpreter.hpp"

// MYT-718: a program and a linked library that declare one class, interface or
// function name. A type of its own under a library's name was skipped when the
// program was compiled, and shared with the library's code when it was loaded.
// Projects: same-name-lib, same-name-second-lib and same-name-consumer, whose
// *Alone projects are compiled without the library.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        // Built and run in the temporary folder.
        std::string projects() { return TempTestFiles::copyOf("library/projects"); }
        std::string libraryProject() { return projects() + "same-name-lib/SameNameLib.mtproj"; }
        std::string secondRoot() { return projects() + "same-name-second-lib/"; }
        std::string consumers() { return projects() + "same-name-consumer/"; }

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // Both declarations have to be named: the program's and the library's.
        template <typename Action>
        void requireClash(Action&& action, const std::vector<std::string>& expected)
        {
            std::string message = "no error";
            try
            {
                action();
            }
            catch (const std::exception& e)
            {
                message = e.what();
            }
            for (const auto& part : expected)
            {
                require(message.find(part) != std::string::npos, "expected '" + part + "', got: " + message);
            }
        }

        vm::bytecode::BytecodeProgram compileProject(const std::string& name)
        {
            auto config = project::ProjectConfigParser().parse(consumers() + name + ".mtproj");
            require(config != nullptr, "cannot parse " + name + ".mtproj");
            return project::ProjectBuilder().compileToProgram(*config);
        }

        // Installs SameNameLib, and SameNameSecondLib, which uses it. Returns
        // the second one: loading it loads both.
        fs::path installLibraries(RemoveOnExit& cleanup)
        {
            installLibrary(libraryProject(), secondRoot(), cleanup);
            installLibrary(libraryProject(), consumers(), cleanup);
            return installLibrary(secondRoot() + "SameNameSecondLib.mtproj", consumers(), cleanup);
        }

        void checkCompile(const std::string& project, const std::vector<std::string>& expected)
        {
            RemoveOnExit cleanup;
            installLibrary(libraryProject(), consumers(), cleanup);
            requireClash([&] { (void)compileProject(project); }, expected);
        }

        // As an exe starts, or a script that calls Library.load.
        void checkLibraryLoadedAfterProgram(ScriptInterpreter& interp, const std::string& project,
                                            const std::vector<std::string>& expected)
        {
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(libraryProject(), consumers(), cleanup);
            interp.loadFromProgram(compileProject(project), true);
            requireClash([&] { interp.loadLibrariesWithDependencies({library.string()}); }, expected);
            require(interp.getEnvironment()->findClass("LibUser") == nullptr,
                    "nothing of a refused library should be registered");
            interp.callStaticMethod("App", "main", {});
        }

        void checkProgramLoadedAfterLibrary(ScriptInterpreter& interp, const std::string& project,
                                            const std::vector<std::string>& expected)
        {
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(libraryProject(), consumers(), cleanup);
            interp.loadLibrariesWithDependencies({library.string()});
            requireClash([&] { interp.loadFromProgram(compileProject(project), true); }, expected);
        }

        void checkOutput(ScriptInterpreter& interp, const std::string& project, const std::string& expected)
        {
            RemoveOnExit cleanup;
            const fs::path library = installLibraries(cleanup);
            const std::string output =
                runConsumerInProcess(interp, consumers() + project + ".mtproj", library, "App", "main", {value::Value{}});
            require(output == expected, "expected:\n" + expected + "got:\n" + output);
        }

        void checkExe(const std::string& project, const std::string& expected)
        {
            RemoveOnExit cleanup;
            installLibraries(cleanup);
            const std::string output = runConsumerExe(consumers() + project + ".mtproj", cleanup);
            require(output.find(expected) != std::string::npos, "expected:\n" + expected + "got:\n" + output);
        }
    }

    void LibraryTestSuite::setupSameNameTests()
    {
        setupSameNameClashTests();
        setupSameNameLibrariesTests();
        const std::vector<std::pair<std::string, std::string>> programs = {
            {"SameDeclaration", "program label 113\nlibrary label 113\ncounter 108\n"},
            {"Calls",
             "lambdas 200000 2000 2000 200000\nsecond 2000 200000 2000\nasync 50000 500\n"
             "lambdas 200000 2000 2000 200000\nsecond 2000 200000 2000\nasync 50000 500\n"},
            {"Overloads", "library pick int, library pick string\nlibrary kind, 2\n"},
            {"Functions",
             "program helper, program pick float, library pick string, 6\n"
             "program judge\n"
             "library helper, library pick int, library pick string, library kind\n"
             "library helper, library kind\n"
             "300000 1 3000 300000\n"},
        };
        for (const auto& [project, expected] : programs)
        {
            addInterpreterCallbackTest("MYT-718 Names shared with a library: " + project, "",
                [project, expected](ScriptInterpreter& interp) { checkOutput(interp, project, expected); });
            addCallbackTest("MYT-718 Names shared with a library, as an exe: " + project, "",
                            [project, expected](ScriptAPI&) { checkExe(project, expected); });
        }
        addInterpreterCallbackTest("MYT-718 A hot loop at the offset of a library's hot loop", "",
            [](ScriptInterpreter& interp)
            {
                RemoveOnExit cleanup;
                const fs::path library = installLibrary(projects() + "twin-loop-lib/TwinLoopLib.mtproj", consumers(), cleanup);
                const std::string output =
                    runConsumerInProcess(interp, consumers() + "TwinLoop.mtproj", library, "App", "main", {value::Value{}});
                require(output == "15000 5000 15000\n", "each loop should run its own code, got: " + output);
            });
    }

    void LibraryTestSuite::setupSameNameClashTests()
    {
        const std::vector<std::pair<std::string, std::vector<std::string>>> clashes = {
            {"ClassTwice", {"class 'Counter' is declared by the program (", "src/ClassTwice.mt) and by library "
                            "'SameNameLib' (", "same-name-lib/src/Lib.mt)"}},
            {"InterfaceTwice", {"interface 'Rule' is declared by the program", " and by library 'SameNameLib'"}},
            {"OtherFile", {"class 'Shared' is declared by the program (", "src/OtherFile.mt) and by library "
                           "'SameNameLib' (", "same-name-lib/src/Shared.mt)", "per name: rename one of them"}},
            {"OlderFile", {"class 'Shared' is declared by the program (", "src/older/Shared.mt) and by library "
                           "'SameNameLib' (", "build both with the same Shared.mt, or rename one of them"}},
        };
        for (const auto& [project, expected] : clashes)
        {
            addCallbackTest("MYT-718 Another declaration than the library's: " + project, "",
                            [project, expected](ScriptAPI&) { checkCompile(project, expected); });
            const std::string alone = project + "Alone";
            addInterpreterCallbackTest("MYT-718 Another declaration, library loaded last: " + project, "",
                [alone, expected](ScriptInterpreter& interp) { checkLibraryLoadedAfterProgram(interp, alone, expected); });
            addInterpreterCallbackTest("MYT-718 Another declaration, library loaded first: " + project, "",
                [alone, expected](ScriptInterpreter& interp) { checkProgramLoadedAfterLibrary(interp, alone, expected); });
        }
    }
}

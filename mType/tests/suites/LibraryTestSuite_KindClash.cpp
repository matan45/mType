#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../../environment/Environment.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../project/mtclib/LibrarySymbolProvider.hpp"
#include "../../project/mtclib/MtcLibSerializer.hpp"
#include "../../services/ScriptInterpreter.hpp"

// MYT-718: a class of the program and an interface of a linked library, or the
// reverse, with one name. Neither was reported: the program compiled against
// whichever a use of the name found first. Projects: kind-clash-lib and, in
// kind-clash-consumer, each program with and without the dependency.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        // Built and run in the temporary folder.
        std::string libraryProject() { return TempTestFiles::copyOf("library/projects") + "kind-clash-lib/KindLib.mtproj"; }
        std::string consumers() { return TempTestFiles::copyOf("library/projects") + "kind-clash-consumer/"; }

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        template <typename Action>
        void requireError(Action&& action, const std::string& expected)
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
            require(message.find(expected) != std::string::npos, "expected '" + expected + "', got: " + message);
        }

        vm::bytecode::BytecodeProgram compileProject(const std::string& name)
        {
            auto config = project::ProjectConfigParser().parse(consumers() + name + ".mtproj");
            require(config != nullptr, "cannot parse " + name + ".mtproj");
            return project::ProjectBuilder().compileToProgram(*config);
        }

        void checkCompile(const std::string& project, const std::string& expected)
        {
            RemoveOnExit cleanup;
            installLibrary(libraryProject(), consumers(), cleanup);
            requireError([&] { (void)compileProject(project); }, expected);
        }

        // The program first, then its library, as an exe starts: a library
        // that got the type after the program was built.
        void checkLibraryLoadedAfterProgram(ScriptInterpreter& interp, const std::string& project,
                                            const std::string& expected)
        {
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(libraryProject(), consumers(), cleanup);
            interp.loadFromProgram(compileProject(project), true);
            requireError([&] { interp.loadLibrariesWithDependencies({library.string()}); }, expected);
            require(interp.getEnvironment()->findClass("Extra") == nullptr,
                    "nothing of a refused library should be registered");
            interp.callStaticMethod("App", "main", {});
        }

        void checkProgramLoadedAfterLibrary(ScriptInterpreter& interp, const std::string& project,
                                            const std::string& expected)
        {
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(libraryProject(), consumers(), cleanup);
            interp.loadLibrariesWithDependencies({library.string()});
            requireError([&] { interp.loadFromProgram(compileProject(project), true); }, expected);
        }

        void checkAliasAvoidsTheClash(ScriptInterpreter& interp)
        {
            using Provider = project::mtclib::LibrarySymbolProvider;
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(libraryProject(), consumers(), cleanup);
            interp.loadFromProgram(compileProject("ClassAlone"), true);
            std::ifstream in(library, std::ios::binary);
            const auto loaded = project::mtclib::MtcLibSerializer::deserialize(in);
            const auto env = interp.getEnvironment();
            Provider::registerLibrarySymbols(loaded, env, {"Shape"}, {{"Shape", "LibShape"}});
            require(env->findInterface("LibShape") != nullptr, "the alias should name the library's interface");
            require(env->findInterface("Shape") == nullptr && env->findClass("Shape") != nullptr,
                    "Shape should stay the program's class");
        }
    }

    void LibraryTestSuite::setupKindClashTests()
    {
        const std::string byLibrary = " by library 'KindLib'";
        const std::string classClash = "class 'Shape' is already defined as an interface" + byLibrary;
        const std::string interfaceClash = "interface 'Tag' is already defined as a class" + byLibrary;
        addCallbackTest("MYT-718 Class named like a linked library's interface", "",
                        [classClash](ScriptAPI&) { checkCompile("ClassClash", classClash); });
        addCallbackTest("MYT-718 Interface named like a linked library's class", "",
                        [interfaceClash](ScriptAPI&) { checkCompile("InterfaceClash", interfaceClash); });

        const std::string inLibrary = "Symbol conflict in library 'KindLib': ";
        const std::vector<std::pair<std::string, std::string>> libraryLast = {
            {"ClassAlone", inLibrary + "interface 'Shape' is already defined as a class in "},
            {"InterfaceAlone", inLibrary + "class 'Tag' is already defined as an interface"},
        };
        for (const auto& [project, expected] : libraryLast)
        {
            addInterpreterCallbackTest("MYT-718 Library type of the other kind, loaded last: " + project, "",
                [project, expected](ScriptInterpreter& interp)
                {
                    checkLibraryLoadedAfterProgram(interp, project, expected);
                });
        }
        for (const auto& [project, expected] : std::vector<std::pair<std::string, std::string>>{
                 {"ClassAlone", classClash}, {"InterfaceAlone", interfaceClash}})
        {
            addInterpreterCallbackTest("MYT-718 Library type of the other kind, loaded first: " + project, "",
                [project, expected](ScriptInterpreter& interp)
                {
                    checkProgramLoadedAfterLibrary(interp, project, expected);
                });
        }
        addInterpreterCallbackTest("MYT-718 An alias keeps a library type of the other kind apart", "",
                                   checkAliasAvoidsTheClash);
    }
}

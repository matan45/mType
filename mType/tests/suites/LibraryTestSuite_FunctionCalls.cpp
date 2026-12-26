#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/utils/LambdaInterface.hpp"

// MYT-744: calls of a library's functions and overloaded methods, MYT-752: of
// its generic ones, run in the test's process and as an exe. The calls that must not compile are in
// LibraryTestSuite_GenericArguments.cpp.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;

    namespace
    {
        struct CallProject
        {
            std::string name;
            std::string library;       // the project files, in projects()
            std::string consumerRoot;
            std::string consumer;
            std::string expected;
        };

        // Built and run in the temporary folder.
        std::string projects() { return TempTestFiles::copyOf("library/projects"); }

        const CallProject kFunctions{
            "MYT-744 Calls of library functions",
            "function-lib/FunctionLib.mtproj",
            "function-consumer/",
            "FunctionCalls.mtproj",
            "1.5 100 0\n42 shows 5\ntrue false\none, two 5\ncrate, array of 2, grower 2\n"
            "true false crate 1.5 true\ntrue true 6 true false\n750\n1.5\n"};

        const CallProject kMethods{
            "MYT-744 Calls of overloaded library methods",
            "method-lib/MethodLib.mtproj",
            "method-consumer/",
            "MethodCalls.mtproj",
            "float 1.5, string a, object\nnum 6, sup 8\nfloats 1.5, floats 1.5, strings 2\n21\n"
            "1.5float 2.5, null true\nfloat 1.5, string b, float 2.5\nfloat 1.5, string c, num 4, sup 9\n"
            "float 3.5, string own, num 4, float 4.5\nsquare 1.5, square s\n3000\n"};

        const CallProject kOverrides{
            "MYT-750 Overrides of library methods",
            "override-lib/OverrideLib.mtproj",
            "override-consumer/",
            "Overrides.mtproj",
            "leaf, A\nstring, string\nKeeper.f, Open.f\n3000\nan item, an int, a tag\n"};

        const CallProject kGenerics{
            "MYT-752 Type parameters of a library",
            "generic-lib/GenericLib.mtproj",
            "generic-consumer/",
            "GenericCalls.mtproj",
            "true true\nfalse false true\nfalse true\ntrue\na b\ncd e\n"};

        std::filesystem::path install(const CallProject& project, RemoveOnExit& cleanup)
        {
            return installLibrary(projects() + project.library, projects() + project.consumerRoot, cleanup);
        }

        std::string consumerOf(const CallProject& project)
        {
            return projects() + project.consumerRoot + project.consumer;
        }

        void requireExpected(const CallProject& project, const std::string& output)
        {
            if (output.find(project.expected) == std::string::npos)
            {
                throw std::runtime_error("expected:\n" + project.expected + "got:\n" + output);
            }
        }

        // MYT-750: the program is compiled with the library, and runs with the
        // next version of it.
        void checkChangedLibrary(ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const std::filesystem::path library = install(kOverrides, cleanup);
            const auto config = project::ProjectConfigParser().parse(consumerOf(kOverrides));
            auto program = project::ProjectBuilder().compileToProgram(*config);
            installLibrary(projects() + "override-lib-v2/OverrideLib.mtproj", projects() + kOverrides.consumerRoot, cleanup);
            interp.loadFromProgram(std::move(program), false);
            interp.loadLibrariesWithDependencies({library.string()});
            interp.runStaticInitializersForLoadedPrograms();

            const std::string found(value::asStringView(interp.callStaticMethod("App", "boxed")));
            if (found != "an item, moved, an int, moved, a tag, moved")
            {
                throw std::runtime_error("the methods should be found in the parent class, got: " + found);
            }
            std::string error;
            try
            {
                interp.callStaticMethod("App", "gone");
            }
            catch (const std::exception& e)
            {
                error = e.what();
            }
            if (error.find("Instance method not found: gone") == std::string::npos)
            {
                throw std::runtime_error("a method with other types should not be called, got: " + error);
            }
        }
    }

    void LibraryTestSuite::setupFunctionCallTests()
    {
        addInterpreterCallbackTest("MYT-750 Library methods moved to a parent class", "", checkChangedLibrary);
        for (const CallProject& project : {kFunctions, kMethods, kOverrides, kGenerics})
        {
            addInterpreterCallbackTest(project.name, "", [project](ScriptInterpreter& interp) {
                RemoveOnExit cleanup;
                const std::filesystem::path library = install(project, cleanup);
                requireExpected(project, runConsumerInProcess(interp, consumerOf(project), library,
                                                              "App", "main", {value::Value{}}));
            });
            addCallbackTest(project.name + " (exe)", "", [project](ScriptAPI&) {
                RemoveOnExit cleanup;
                install(project, cleanup);
                requireExpected(project, runConsumerExe(consumerOf(project), cleanup));
            });
        }
        addInterpreterCallbackTest("MYT-744 A lambda keeps its interface when its library is unloaded", "",
                                   [](ScriptInterpreter& interp) {
            RemoveOnExit cleanup;
            const std::filesystem::path library = install(kFunctions, cleanup);
            runConsumerInProcess(interp, consumerOf(kFunctions), library, "App", "main",
                                 {value::Value{}});
            const value::Value lambda = interp.callStaticMethod("App", "theirs");
            interp.unloadLibrary("FunctionLib");
            if (vm::runtime::utils::LambdaInterface::of(*value::asLambda(lambda)) != "Grower")
            {
                throw std::runtime_error("the lambda should still be a Grower");
            }
        });
    }
}

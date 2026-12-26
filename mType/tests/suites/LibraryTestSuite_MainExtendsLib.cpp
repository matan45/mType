#include "LibraryTestSuite.hpp"
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptInterpreter.hpp"

// MYT-719: a class of the main program that extends a library class. The main
// program is registered before its libraries, so the class had no parent, a
// field layout without the inherited fields, and its annotations were checked
// before the library's types existed. Projects: extend-lib-base <- extend-lib
// <- extend-consumer (whose App has one static method per case).
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        // Built and run in the temporary folder.
        std::string projects() { return TempTestFiles::copyOf("library/projects"); }

        // App's cases in main's order, with what each prints.
        const std::vector<std::pair<std::string, std::string>> kCases = {
            {"fields", "fields: 5 100 / 10 100 7\n"},
            {"defaults", "defaults: 3 b 10 7 17\n"},
            {"methods", "methods: 3\n"},
            {"abstractParent", "abstract: 12\n"},
            {"genericParent", "generic: 12 12\n"},
            {"exceptions", "exceptions: LibError one\nexceptions: Exception two\n"},
            {"statics", "statics: hey! 1\n"},
            {"reflection", "reflection: MainCounter LibCounter Object \n"},
            {"conversions", "conversions: true false 3\n"},
            {"lambdas", "lambdas: 20 6\n"},
            {"annotations", "annotations: 16 failed default failing\n"},
            {"libraryOnLibrary", "libraryOnLibrary: C5B6A1 132\n"},
            {"openCasts", "openCasts: true false\n"},
            {"abstractOverloads", "overloads: apple 3, count 4, apples 0, none\n"},
            {"cells", "cells: 704 804 true false false\n"},
            {"hotLoop", "hotLoop: 20000 20000 100 260000\n"},
        };

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        void requireContains(const std::string& text, const std::string& part)
        {
            require(text.find(part) != std::string::npos, "expected '" + part + "' in:\n" + text);
        }

        std::string withoutCarriageReturns(std::string text)
        {
            std::erase(text, '\r');
            return text;
        }

        // Builds both libraries and installs them beside the consumer.
        // Returns ExtendLib's copy.
        fs::path installExtendLibraries(RemoveOnExit& cleanup)
        {
            const std::string base = projects() + "extend-lib-base/ExtendBase.mtproj";
            installLibrary(base, projects() + "extend-lib", cleanup);
            installLibrary(base, projects() + "extend-consumer", cleanup);
            return installLibrary(projects() + "extend-lib/ExtendLib.mtproj", projects() + "extend-consumer", cleanup);
        }

        // completeFirst: the program is completed before the library loads, as
        // a .mtc is that calls loadLibrary itself.
        void requireConsumerPrints(ScriptInterpreter& interp, const std::string& method, const std::string& expected,
                                   bool completeFirst = false)
        {
            RemoveOnExit cleanup;
            const fs::path library = installExtendLibraries(cleanup);
            const std::string output = withoutCarriageReturns(runConsumerInProcess(
                interp, projects() + "extend-consumer/ExtendConsumer.mtproj", library, "App", method, {}, completeFirst));
            require(output == expected, "App." + method + " should print:\n" + expected + "printed:\n" + output);
        }

        vm::bytecode::BytecodeProgram compileProject(const std::string& path)
        {
            auto config = project::ProjectConfigParser().parse(path);
            require(config != nullptr, "cannot parse " + path);
            return project::ProjectBuilder().compileToProgram(*config);
        }

        template <typename Action>
        std::string errorOf(Action&& action)
        {
            try
            {
                action();
            }
            catch (const std::exception& e)
            {
                return e.what();
            }
            return "no error";
        }

        void checkExe()
        {
            RemoveOnExit cleanup;
            installExtendLibraries(cleanup);
            std::string expected;
            for (const auto& [method, output] : kCases) expected += output;
            const std::string output = withoutCarriageReturns(
                runConsumerExe(projects() + "extend-consumer/ExtendConsumer.mtproj", cleanup));
            require(output == expected, "the exe should print:\n" + expected + "printed:\n" + output);
        }

        // A host that loads the program completely, then a library: the
        // library load itself links the main program's classes.
        void checkLibraryLoadedAfterCompleteProgram(ScriptInterpreter& interp)
        {
            const fs::path consumerRoot = projects() + "reflect-consumer";
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(projects() + "reflect-lib/ReflectLib.mtproj", consumerRoot, cleanup);
            interp.loadFromProgram(compileProject((consumerRoot / "ReflectConsumer.mtproj").string()), true);
            interp.loadLibrariesWithDependencies({library.string()});
            interp.runStaticInitializersForLoadedPrograms();
            interp.callStaticMethod("App", "mainSubclassOfLib", {});
        }

        void checkMissingLibraryIsReported(ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            installExtendLibraries(cleanup);
            interp.loadFromProgram(compileProject(projects() + "extend-consumer/ExtendConsumer.mtproj"), false);
            requireContains(errorOf([&] { interp.runStaticInitializersForLoadedPrograms(); }),
                            "but no loaded program or library defines");
        }

        // A library replaced by a version without the field (Java's
        // NoSuchFieldError). The JIT used to store into and read from the
        // missing field without an error.
        void checkRemovedBaseField(ScriptInterpreter& interp, const std::string& method)
        {
            RemoveOnExit cleanup;
            const fs::path library = installExtendLibraries(cleanup);
            auto program = compileProject(projects() + "extend-consumer/ExtendConsumer.mtproj");
            installLibrary(projects() + "extend-lib-base-v2/ExtendBase.mtproj", projects() + "extend-consumer", cleanup);
            interp.loadFromProgram(std::move(program), false);
            interp.addLibrarySearchPath(library.parent_path().string());
            interp.loadLibrariesWithDependencies({library.string()});
            interp.runStaticInitializersForLoadedPrograms();
            requireContains(errorOf([&] { interp.callStaticMethod("App", method, {}); }),
                            "Field 'x' not found on class 'MainNode'");
        }

        // `mType --build` (one .mtc per source): the packages' classes are known
        // to the compiler, as in an exe build.
        void checkBuildLinksPackages()
        {
            RemoveOnExit cleanup;
            installExtendLibraries(cleanup);
            auto config = project::ProjectConfigParser().parse(projects() + "extend-consumer/ExtendConsumer.mtproj");
            require(config != nullptr, "cannot parse ExtendConsumer.mtproj");
            cleanup.paths.push_back(fs::path(config->projectRoot) / config->output.directory);
            const auto result = project::ProjectBuilder().build(*config);
            require(result.success, "--build should compile a class that extends a package's class");
        }

        void checkUnloadIsRefused(ScriptInterpreter& interp)
        {
            const fs::path consumerRoot = projects() + "reflect-consumer";
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(projects() + "reflect-lib/ReflectLib.mtproj", consumerRoot, cleanup);
            const std::string project = (consumerRoot / "ReflectConsumer.mtproj").string();
            (void)runConsumerInProcess(interp, project, library, "App", "mainSubclassOfLib", {});
            requireContains(errorOf([&] { interp.unloadLibrary("ReflectLib"); }),
                            "Cannot unload library 'ReflectLib': class 'MainChild' extends its class 'LibGreeter'");
            // Nothing was removed: the subclass still works.
            interp.callStaticMethod("App", "mainSubclassOfLib", {});
        }
    }

    void LibraryTestSuite::setupMainExtendsLibTests()
    {
        for (const auto& testCase : kCases)
        {
            addInterpreterCallbackTest("MYT-719 Main class of a library parent: " + testCase.first, "",
                [testCase](ScriptInterpreter& interp)
                {
                    requireConsumerPrints(interp, testCase.first, testCase.second);
                });
        }
        for (const std::string method : {"annotations", "reflection", "abstractParent"})
        {
            const auto it = std::find_if(kCases.begin(), kCases.end(),
                                         [&](const auto& testCase) { return testCase.first == method; });
            addInterpreterCallbackTest("MYT-719 Library loaded by a complete program: " + method, "",
                [testCase = *it](ScriptInterpreter& interp)
                {
                    requireConsumerPrints(interp, testCase.first, testCase.second, true);
                });
        }
        addCallbackTest("MYT-719 Main class of a library parent (exe)", "", [](ScriptAPI&) { checkExe(); });
        addInterpreterCallbackTest("MYT-719 Library loaded after a complete program", "",
                                   checkLibraryLoadedAfterCompleteProgram);
        addInterpreterCallbackTest("MYT-719 Missing parent library is reported at startup", "",
                                   checkMissingLibraryIsReported);
        for (const std::string method : {"readBaseField", "storeBaseField"})
        {
            addInterpreterCallbackTest("MYT-719 Field removed from the library: " + method, "",
                [method](ScriptInterpreter& interp) { checkRemovedBaseField(interp, method); });
        }
        addCallbackTest("MYT-719 Project build links its packages", "",
                        [](ScriptAPI&) { checkBuildLinksPackages(); });
        addInterpreterCallbackTest("MYT-719 Unload refused while a main class extends the library", "",
                                   checkUnloadIsRefused);
    }
}

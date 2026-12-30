#include "LibraryTestSuite.hpp"
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/FunctionRegistry.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"

// MYT-718: two libraries that declare one class name. Different declarations
// do not load together; the same one is shared, and stays while one of its
// libraries is loaded. same-name-other-lib has another Counter than
// same-name-lib, same-name-twin-lib the same Shared.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        // Built and run in the temporary folder.
        std::string projects() { return TempTestFiles::copyOf("library/projects"); }
        std::string consumers() { return projects() + "same-name-consumer/"; }
        std::string libraryProject() { return projects() + "same-name-lib/SameNameLib.mtproj"; }
        std::string twinProject() { return projects() + "same-name-twin-lib/SameNameTwinLib.mtproj"; }
        std::string otherProject() { return projects() + "same-name-other-lib/SameNameOtherLib.mtproj"; }

        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        void loadProgram(ScriptInterpreter& interp, const std::string& name)
        {
            const auto config = project::ProjectConfigParser().parse(consumers() + name + ".mtproj");
            require(config != nullptr, "cannot parse " + name + ".mtproj");
            interp.loadFromProgram(project::ProjectBuilder().compileToProgram(*config), true);
        }

        void requireText(ScriptInterpreter& interp, const std::string& className, const std::string& expected)
        {
            const auto result = interp.callStaticMethod(className, "use", {});
            const std::string text = value::isAnyString(result) ? std::string(value::asStringView(result)) : "no string";
            require(text == expected, className + ".use(): expected '" + expected + "', got '" + text + "'");
        }

        void requireOwner(ScriptInterpreter& interp, const std::string& library)
        {
            const auto shared = interp.getEnvironment()->findClass("Shared");
            require(shared != nullptr, "Shared should still be there");
            require(shared->getOrigin().library == library,
                    "Shared should be of '" + library + "', is of '" + shared->getOrigin().library + "'");
            require(interp.getEnvironment()->findInterface("Labelled") != nullptr, "Labelled should still be there");
        }

        template <typename Action>
        void requireCounterClash(Action&& action)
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
            for (const std::string part : {"class 'Counter' is declared by library '", "'SameNameLib' (",
                                           "same-name-lib/src/Lib.mt)", "'SameNameOtherLib' (",
                                           "same-name-other-lib/src/Other.mt)", "rename one of them"})
            {
                require(message.find(part) != std::string::npos, "expected '" + part + "', got: " + message);
            }
        }

        void checkOtherClassAtLoad(ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(libraryProject(), consumers(), cleanup);
            const fs::path other = installLibrary(otherProject(), consumers(), cleanup);
            loadProgram(interp, "Host");
            interp.loadLibraryWithDependencies(library.string());
            interp.runStaticInitializersForLoadedPrograms();
            requireCounterClash([&] { interp.loadLibraryWithDependencies(other.string()); });
            require(interp.getEnvironment()->findClass("OtherUser") == nullptr,
                    "nothing of a refused library should be registered");
            requireText(interp, "SharedUser", "library label 113");
            // Its name is free again once the first library is gone.
            interp.unloadLibrary("SameNameLib");
            interp.loadLibraryWithDependencies(other.string());
            interp.runStaticInitializersForLoadedPrograms();
            require(value::asInt(interp.callStaticMethod("OtherUser", "use", {})) == 2, "OtherUser.use() should be 2");
        }

        void checkOtherClassAtLink()
        {
            RemoveOnExit cleanup;
            installLibrary(libraryProject(), consumers(), cleanup);
            installLibrary(otherProject(), consumers(), cleanup);
            const auto config = project::ProjectConfigParser().parse(consumers() + "TwoLibraries.mtproj");
            require(config != nullptr, "cannot parse TwoLibraries.mtproj");
            requireCounterClash([&] { (void)project::ProjectBuilder().compileToProgram(*config); });
        }

        void requireBothRun(ScriptInterpreter& interp)
        {
            requireText(interp, "SharedUser", "library label 113");
            requireText(interp, "TwinUser", "twin label 113, twin helper");
            // Hot, so that compiled code has to go with an unloaded library.
            require(value::asInt(interp.callStaticMethod("TwinUser", "many", {value::Value(int64_t{2000})})) == 2000,
                    "TwinUser.many(2000) should be 2000");
        }

        // One of two libraries with the same Shared is unloaded, and comes back.
        void checkSharedClass(ScriptInterpreter& interp, bool unloadOwner)
        {
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(libraryProject(), consumers(), cleanup);
            const fs::path twin = installLibrary(twinProject(), consumers(), cleanup);
            loadProgram(interp, "Host");
            interp.loadLibraryWithDependencies((unloadOwner ? library : twin).string());
            interp.loadLibraryWithDependencies((unloadOwner ? twin : library).string());
            interp.runStaticInitializersForLoadedPrograms();
            requireOwner(interp, unloadOwner ? "SameNameLib" : "SameNameTwinLib");
            for (int round = 0; round < 2; ++round)
            {
                requireBothRun(interp);
                interp.unloadLibrary("SameNameLib");
                requireOwner(interp, "SameNameTwinLib");
                require(interp.getEnvironment()->findClass("SharedUser") == nullptr, "SharedUser should be gone");
                require(interp.getEnvironment()->getFunctionRegistry()->hasFunction("helper"),
                        "the twin library's helper should still be there");
                require(!interp.getEnvironment()->getFunctionRegistry()->hasFunction("pick"), "pick should be gone");
                requireText(interp, "TwinUser", "twin label 113, twin helper");
                interp.loadLibraryWithDependencies(library.string());
                interp.runStaticInitializersForLoadedPrograms();
            }
            requireBothRun(interp);
            interp.unloadLibrary("SameNameTwinLib");
            requireOwner(interp, "SameNameLib");
            requireText(interp, "SharedUser", "library label 113");
            interp.unloadLibrary("SameNameLib");
            require(interp.getEnvironment()->findClass("Shared") == nullptr, "Shared should be gone with its last library");
            require(interp.getEnvironment()->findInterface("Labelled") == nullptr, "Labelled should be gone too");
        }

        // The program declares Shared, and is loaded after the library.
        void checkProgramKeepsShared(ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const fs::path library = installLibrary(libraryProject(), consumers(), cleanup);
            interp.loadLibraryWithDependencies(library.string());
            loadProgram(interp, "HostShared");
            interp.runStaticInitializersForLoadedPrograms();
            requireText(interp, "SharedUser", "library label 113");
            interp.unloadLibrary("SameNameLib");
            requireOwner(interp, "");
        }
    }

    void LibraryTestSuite::setupSameNameLibrariesTests()
    {
        addInterpreterCallbackTest("MYT-718 Two libraries, another class of one name: load", "",
                                   [](ScriptInterpreter& interp) { checkOtherClassAtLoad(interp); });
        addCallbackTest("MYT-718 Two libraries, another class of one name: link", "",
                        [](ScriptAPI&) { checkOtherClassAtLink(); });
        addInterpreterCallbackTest("MYT-718 Two libraries with the same class: its first one unloaded", "",
                                   [](ScriptInterpreter& interp) { checkSharedClass(interp, true); });
        addInterpreterCallbackTest("MYT-718 Two libraries with the same class: the other one unloaded", "",
                                   [](ScriptInterpreter& interp) { checkSharedClass(interp, false); });
        addInterpreterCallbackTest("MYT-718 A class of program and library: the library unloaded", "",
                                   [](ScriptInterpreter& interp) { checkProgramKeepsShared(interp); });
    }
}

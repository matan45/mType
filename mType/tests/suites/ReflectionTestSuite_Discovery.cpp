#include "ReflectionTestSuite.hpp"
#include "../testFramework/TestTempDir.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempTestFiles.hpp"
#include "../testFramework/ParityRun.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/InterfaceRegistry.hpp"
#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/NativeArray.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-556: script-side discovery (lib/reflect's Library): the loaded
// libraries, their classes and interfaces, classes by annotation, a class's
// library and source file, mtest's discover(); a .mtcLib with no sources on
// disk, unload, rebuild, and the first host query (MYT-488). Every test runs
// with and without the JIT.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        // The library projects: "shapes/src/Shapes.mt" (DiscoveryShapes, no
        // imports) and "bundle/src/Bundle.mt" (DiscoveryBundle, bundles
        // lib/reflect); the consumer "consumer/src/Main.mt".
        // Built and run in the temporary folder.
        std::string discovery() { return TempTestFiles::copyOf("reflection/discovery"); }
        const std::string kHost = "mType/tests/testFiles/reflection/host/";

        void check(bool ok, const std::string& message)
        {
            if (!ok) throw std::runtime_error(message);
        }

        // What `run` printed.
        template<typename Run>
        std::string captured(Run run)
        {
            std::ostringstream output;
            std::streambuf* previous = std::cout.rdbuf(output.rdbuf());
            try
            {
                run();
            }
            catch (...)
            {
                std::cout.rdbuf(previous);
                throw;
            }
            std::cout.rdbuf(previous);
            return output.str();
        }

        std::string nameOf(services::ScriptAPI& api, const services::api::Class& cls)
        {
            const value::Value name = api.callMethod(cls.asValue(), "getName", {});
            check(value::isAnyString(name), "Class.getName() did not return a string");
            return std::string(value::asStringView(name));
        }

        const std::string kConsumerExpected =
            "loaded: <main> DiscoveryShapes\n"
            "classes: Circle Helper Square\n"
            "interfaces: Measured\n"
            "with Shape: Circle Square\n"
            "program-wide Shape: Circle Square\n"
            "Circle: same Library=true file=true\n"
            "Measured: file=true\n"
            "Class is the main program's: true\n"
            "unloaded: <main>\n"
            "Class still there: Class\n"
            "Circle gone: Class not found: Circle\n"
            "kept Library: library 'DiscoveryShapes' is not loaded\n"
            "reloaded: <main> DiscoveryShapes\n"
            "new Library: true classes: Circle Helper Square\n";

        // A consumer of DiscoveryShapes built with its sources removed: discovery
        // from the loaded metadata, an unload that keeps the bundled Class, a
        // stale Library, a reload; then the host query on the reloaded library.
        void checkWithoutSources(services::ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const fs::path consumerRoot = discovery() + "consumer";
            const fs::path library =
                installLibraryWithoutSources(discovery() + "shapes/DiscoveryShapes.mtproj", consumerRoot, cleanup);
            auto args = std::make_shared<value::NativeArray>(1, value::ValueType::STRING);
            args->set(0, value::Value(library.string()));
            const std::string output = runConsumerInProcess(
                interp, (consumerRoot / "DiscoveryConsumer.mtproj").string(), library, "App", "main",
                {value::Value(args)});
            requireIdentical("The discovery consumer", kConsumerExpected, output);

            services::ScriptAPI api(interp.getEnvironment(), interp.getVM().get());
            std::string names;
            for (const auto& cls : api.findClassesWithAnnotation("Shape"))
            {
                names += (names.empty() ? "" : " ") + nameOf(api, cls);
            }
            check(names == "Circle Square", "MYT-556: the host query found [" + names + "]");

            auto circle = interp.getEnvironment()->findClass("Circle");
            check(circle && circle->getOrigin().library == "DiscoveryShapes", "MYT-556: Circle should be DiscoveryShapes's");
            const std::string& file = circle->getOrigin().sourceFile;
            check(!file.empty() && !fs::exists(file),
                  "MYT-556: Circle's source file should be recorded and gone, got [" + file + "]");
        }

        // Built, and installed beside the project.
        fs::path installBundle(RemoveOnExit& cleanup)
        {
            return installLibrary(discovery() + "bundle/DiscoveryBundle.mtproj", discovery() + "bundle", cleanup);
        }

        const std::string kWithout = "libraries: <main>\nProbe: not loaded\n";
        const std::string kWith = "libraries: <main> DiscoveryBundle\nProbe: DiscoveryBundle\n";

        // Unloading a library that bundles lib/reflect leaves the program's
        // own reflection classes, registered first (the script loads the
        // library from the path written in for LIBRARY).
        void checkUnloadKeepsBundled(services::ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const fs::path library = installBundle(cleanup);
            std::stringstream script;
            script << std::ifstream(kHost + "discoveryUnloadBundled.mt").rdbuf();
            std::string text = script.str();
            text.replace(text.find("LIBRARY"), std::string("LIBRARY").size(), library.generic_string());
            const std::string file = TempTestFiles::copyOf("reflection/host") + "unload.mt";
            std::ofstream(file) << text;
            const std::string output = captured([&] { interp.runScript(file); });
            requireIdentical("The bundled unload", "loaded: DiscoveryBundle classes=1\n"
                                                  "Class: Class, Method: Method\n"
                                                  "Probe: Class not found: Probe\n"
                                                  "libraries: 1\n", output);
        }

        // MYT-663: an import alias is a second registry name of the library's
        // definition, and goes with it.
        void checkUnloadRemovesAliases(services::ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const fs::path root = tests::testFramework::TestTempDir::path() / "mtype_myt663_unload";
            cleanup.paths.push_back(root);
            const fs::path library = installLibrary(discovery() + "shapes/DiscoveryShapes.mtproj", root, cleanup);
            interp.loadLibraryWithDependencies(library.string());
            auto env = interp.getEnvironment();
            env->registerClass("Disc", env->findClass("Circle"));
            env->getInterfaceRegistry()->registerInterface("Sized", env->findInterface("Measured"));
            interp.unloadLibrary("DiscoveryShapes");
            for (const char* name : { "Circle", "Disc" })
            {
                check(!env->findClass(name), std::string("MYT-663: ") + name + " should be gone after the unload");
            }
            for (const char* name : { "Measured", "Sized" })
            {
                check(!env->findInterface(name), std::string("MYT-663: ") + name + " should be gone after the unload");
            }
        }

        // `script` compiled afresh by an interpreter of its own, as a host
        // rebuilds (ScriptApiNativeTestSuite's MYT-370 test).
        vm::bytecode::BytecodeProgram compiledAfresh(const std::string& script)
        {
            RemoveOnExit cleanup;
            const fs::path mtc = fs::temp_directory_path() /
                                 ("discovery_rebuild_" + std::to_string(std::random_device{}()) + ".mtc");
            cleanup.paths.push_back(mtc);
            {
                services::ScriptInterpreter compiler;
                compiler.compileToFile(script, mtc.string());
            }
            std::ifstream in(mtc, std::ios::binary);
            check(in.good(), "could not read back " + mtc.string());
            return vm::bytecode::BytecodeProgram::deserialize(in);
        }

        // A rebuild releases the loaded libraries: the rebuilt program lists
        // none (it used to list a library whose classes the rebuild had
        // cleared), and the library can be loaded again (it used to be
        // skipped as already loaded).
        void checkRebuild(services::ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const fs::path library = installBundle(cleanup);
            const std::string script = kHost + "discoveryRebuild.mt";
            auto rebuild = [&](bool loadLibrary) {
                vm::bytecode::BytecodeProgram program = compiledAfresh(script);
                return captured([&] {
                    interp.resetForRebuild();
                    if (loadLibrary) interp.loadLibraryWithDependencies(library.string());
                    interp.runFromProgram(std::move(program));
                });
            };

            requireIdentical("Before the library is loaded", kWithout, rebuild(false));
            requireIdentical("With the library loaded", kWith, rebuild(true));
            requireIdentical("Rebuilt", kWithout, rebuild(false));
            requireIdentical("Loaded again after the rebuild", kWith, rebuild(true));
        }
    }

    void ReflectionTestSuite::setupMyt556Tests()
    {
        // === MYT-556: the main program's classes and interfaces (AC1, AC4) ===
        addOutputVerificationTest("MYT-556 Discovery All Classes", passPath + "discoveryAllClasses.mt");

        // === MYT-556: by annotation (AC2) ===
        addOutputVerificationTest("MYT-556 Discovery By Annotation", passPath + "discoveryByAnnotation.mt");

        // === MYT-556: a class's library and source file (AC3) ===
        addOutputVerificationTest("MYT-556 Discovery Class Library", passPath + "discoveryClassLibrary.mt");
        addMtcRoundTripTest("MYT-556 Discovery Class Library (.mtc)", passPath + "discoveryClassLibrary.mt");

        // === MYT-556: lib/mtest finds suites without addClass (AC7) ===
        addOutputVerificationTest("MYT-556 mtest Discover", passPath + "mtestDiscover.mt");

        // === MYT-556: libraries without sources, unload, rebuild (AC5, AC6) ===
        addInterpreterCallbackTest("MYT-556 Discovery Without Sources And After Unload", "", checkWithoutSources);
        addInterpreterCallbackTest("MYT-556 Unload Keeps Bundled Classes", "", checkUnloadKeepsBundled);
        addInterpreterCallbackTest("MYT-663 Unload Removes Aliases", "", checkUnloadRemovesAliases);
        addInterpreterCallbackTest("MYT-556 Discovery After resetForRebuild", "", checkRebuild);

        // === MYT-556: errors ===
        addTestFromFile("MYT-556 Discovery Unload Main", errorPath + "discoveryUnloadMain.mt",
                        TestType::ERROR_EXPECTED, "Library.unload: the main program cannot be unloaded");
    }
}

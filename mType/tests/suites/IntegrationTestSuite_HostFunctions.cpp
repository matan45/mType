#include "IntegrationTestSuite.hpp"
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <span>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>
#include "../testFramework/InProcessLibraryConsumer.hpp"
#include "../testFramework/TempProjects.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/StringValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/JitProfiler.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-754: a function that calls one of the embedding program was never
// compiled. The program does not know what such a function returns, whether it
// was registered before the script was compiled or after it.
namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptInterpreter;

    namespace
    {
        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        value::Value twice(void*, environment::NativeContext&, std::span<const value::Value> arguments)
        {
            return value::Value(value::asInt(arguments[0]) * 2);
        }

        value::Value half(void*, environment::NativeContext&, std::span<const value::Value> arguments)
        {
            return value::Value(static_cast<double>(value::asInt(arguments[0])) / 2);
        }

        value::Value text(void*, environment::NativeContext&, std::span<const value::Value> arguments)
        {
            return value::stringValue("t" + std::to_string(value::asInt(arguments[0])));
        }

        value::Value nothing(void*, environment::NativeContext&, std::span<const value::Value>)
        {
            return std::monostate{};
        }

        void registerHost(ScriptInterpreter& interp)
        {
            const auto natives = interp.getEnvironment()->getNativeRegistry();
            natives->registerNativeFunction("__native__h_twice", {nullptr, twice});
            natives->registerNativeFunction("__native__h_half", {nullptr, half});
            natives->registerNativeFunction("__native__h_text", {nullptr, text});
            natives->registerNativeFunction("__native__h_nothing", {nullptr, nothing});
        }

        const std::string kSource =
            "class App {\n"
            "  public static function twice(int i): int { int x = __native__h_twice(i); return x + 1; }\n"
            "  public static function direct(int i): int { return __native__h_twice(i); }\n"
            "  public static function half(int i): float { return __native__h_half(i) * 4.0; }\n"
            "  public static function text(int i): string { return __native__h_text(i) + i; }\n"
            "  public static function silent(int i): int { __native__h_nothing(i); return i; }\n"
            "  public static function steps(int n): string {\n    int sum = 0;\n    float halves = 0.0;\n    string last = \"\";\n"
            "    for (int i = 0; i < n; i++) {\n"
            "      sum = sum + App::twice(i) + App::direct(i) + App::silent(i);\n"
            "      halves = halves + App::half(i);\n      last = App::text(i);\n    }\n"
            "    return sum + \"/\" + halves + \"/\" + last;\n  }\n"
            "  public static function loop(int n): string {\n    int sum = 0;\n    string last = \"\";\n"
            "    for (int i = 0; i < n; i++) {\n      int x = __native__h_twice(i);\n      __native__h_nothing(i);\n"
            "      sum = sum + x;\n      last = __native__h_text(i);\n    }\n    return sum + \"/\" + last;\n  }\n"
            "}\n";

        void setThresholds(ScriptInterpreter& interp)
        {
            const auto vm = interp.getVM();
            if (!vm->isJitEnabled()) return;
            vm->getJitProfiler()->setHotThreshold(100);
            vm->getOSRManager()->getLoopProfiler().setOsrThreshold(500);
        }

        void requireText(ScriptInterpreter& interp, const std::string& method, const std::string& expected)
        {
            const value::Value result = interp.callStaticMethod("App", method, {value::Value(int64_t{2000})});
            const std::string got = value::isAnyString(result) ? std::string(value::asStringView(result)) : "no text";
            require(got == expected, method + ": expected " + expected + ", got " + got);
        }

        template <typename Call>
        void requireMissing(const std::string& where, const Call& call)
        {
            std::string message = "none";
            try { (void)call(); }
            catch (const std::exception& e) { message = e.what(); }
            require(message.find("Function not found: __native__h_twice") != std::string::npos,
                    where + ": wrong error of a missing host function: " + message);
        }

        void requireNoHost(ScriptInterpreter& interp)
        {
            const std::vector<value::Value> three{value::Value(int64_t{3})};
            for (const std::string method : {"steps", "loop"})
                requireMissing(method, [&] { return interp.callStaticMethod("App", method, three); });
            requireMissing("the host", [&] { return interp.callFunction("__native__h_twice", three); });
        }

        void checkHostFunctions(ScriptInterpreter& interp)
        {
            setThresholds(interp);
            // Each step adds (2i + 1) + 2i + i.
            requireText(interp, "steps", "9997000/3.998e+06/t19991999");
            requireText(interp, "loop", "3998000/t1999");
            const auto vm = interp.getVM();
            if (vm->isJitEnabled())
            {
                for (const std::string name : {"twice", "direct", "half", "text", "silent"})
                    require(vm->getJitCodeCache()->contains(vm->getProgram()->id(), "App::" + name + "/int$static"),
                            "App::" + name + " should be compiled");
                for (const auto& [id, profile] : vm->getOSRManager()->getLoopProfiler().getProfiles())
                    require(!profile.osrFailed, "a loop failed to compile: " +
                            std::string(vm::jit::osrBailoutReasonName(profile.bailoutReason)));
            }
            // As when a plugin is unloaded: compiled code looks the name up again.
            interp.getEnvironment()->getNativeRegistry()->unregisterNativeFunction("__native__h_twice");
            for (const auto* program : vm->getPrograms()) program->clearNativeCacheSlots();
            requireNoHost(interp);
        }

        // The source as a file, with room for the .mtc beside it.
        std::filesystem::path sourceFile(RemoveOnExit& cleanup)
        {
            const auto script = std::filesystem::temp_directory_path() / "mtype_host_functions.mt";
            cleanup.paths = {script, std::filesystem::path(script).replace_extension(".mtc")};
            std::ofstream(script) << kSource;
            return script;
        }

        void checkRegisteredBefore(ScriptInterpreter& interp)
        {
            registerHost(interp);
            RemoveOnExit cleanup;
            interp.runScript(sourceFile(cleanup).string());
            checkHostFunctions(interp);
        }

        // The host compiles the program, and another one without its functions
        // runs it: they were called as if they were code of the script.
        void checkCompiledByTheHost(ScriptInterpreter& interp)
        {
            RemoveOnExit cleanup;
            const auto script = sourceFile(cleanup);
            const std::string compiled = std::filesystem::path(script).replace_extension(".mtc").string();
            ScriptInterpreter host;
            registerHost(host);
            host.compileToFile(script.string(), compiled);
            interp.loadCompiledBytecode(compiled);
            requireNoHost(interp);
            registerHost(interp);
            checkHostFunctions(interp);
        }

        // The program is built without the host, as a .mtc or an exe is.
        void checkRegisteredAfter(ScriptInterpreter& interp)
        {
            TempProjects projects("hostfunctions");
            loadWithLibraries(interp, projects.program(kSource), {});
            registerHost(interp);
            checkHostFunctions(interp);
        }
    }

    void IntegrationTestSuite::setupHostFunctionTests()
    {
        addInterpreterCallbackTest("MYT-754 Host Functions Registered Before The Compile", "", checkRegisteredBefore);
        addInterpreterCallbackTest("MYT-754 Host Functions Registered After The Compile", "", checkRegisteredAfter);
        addInterpreterCallbackTest("MYT-754 Host Functions Of A Program The Host Compiled", "", checkCompiledByTheHost);
    }
}

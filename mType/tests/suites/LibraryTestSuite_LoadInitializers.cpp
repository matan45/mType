#include "LibraryTestSuite.hpp"
#include <cstdint>
#include <exception>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "../testFramework/TempProjects.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../runtime/EventLoop.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/AsyncPromiseValue.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-719: a script's loadLibrary() runs the static initializers of what it
// loads, before the script can use it. They did not run, so the library's
// static fields were null. One that fails is an error of the call, which
// leaves nothing of the library behind.
namespace tests::testSuite
{
    using namespace testFramework;
    using namespace services;
    namespace fs = std::filesystem;

    namespace
    {
        void require(bool condition, const std::string& message)
        {
            if (!condition) throw std::runtime_error(message);
        }

        // An error names the file of the initializer: a path of this machine.
        std::string withoutLocations(std::string text)
        {
            for (size_t at = text.find(" (at "); at != std::string::npos; at = text.find(" (at "))
            {
                text.erase(at, text.find(')', at) - at + 1);
            }
            return text;
        }

        // How the program that calls loadLibrary was started.
        enum class Start { Exe, Script };

        // As the launcher starts an exe: loaded, initialized, a method called.
        // As mType runs a .mtc: its top-level code, which calls App::run.
        void requireRun(ScriptInterpreter& interp, Start start, vm::bytecode::BytecodeProgram program,
                        const std::string& expected)
        {
            value::Value result;
            if (start == Start::Exe)
            {
                interp.loadFromProgram(std::move(program), true);
                result = interp.callStaticMethod("App", "run", {});
            }
            else
            {
                interp.runFromProgram(std::move(program));
                result = interp.getStaticField("App", "result");
            }
            const std::string got =
                withoutLocations(value::isAnyString(result) ? std::string(value::asStringView(result)) : "no string");
            require(got == expected, "expected '" + expected + "', got '" + got + "'");
        }

        // A program whose App::run has `body`.
        std::string app(Start start, const std::string& body, const std::string& declarations = "")
        {
            return "import * from \"exceptions/Exception.mt\";\n" + declarations +
                   "class App {\n  public static string result = \"not run\";\n"
                   "  public static function run(): string {\n" + body + "  }\n}\n" +
                   (start == Start::Script ? "App::result = App::run();\n" : "");
        }

        std::string load(const fs::path& library)
        {
            return "loadLibrary(\"" + library.generic_string() + "\");";
        }

        // The error of loading it, as the script catches it.
        std::string tryLoad(const fs::path& library)
        {
            return "    try { " + load(library) + " return \"loaded\"; }\n"
                   "    catch (Exception e) { return e.getMessage(); }\n";
        }

        // Tick counts the runs of its initializer in a class of its own.
        const std::string kTickSource =
            "class Runs {\n  public static int count = 0;\n"
            "  public static function next(): int { Runs::count = Runs::count + 1; return Runs::count; }\n}\n"
            "class Tick {\n  public static int runs = Runs::next();\n  public static int[] data = new int[3];\n"
            "  public static function text(): string { return \"\" + Tick::runs + \"/\" + Tick::data.length; }\n}\n";

        void checkOnce(ScriptInterpreter& interp, Start start)
        {
            TempProjects projects("init_once");
            const std::string loadIt = load(projects.library("TickLib", kTickSource));
            const std::string source = app(start,
                "    " + loadIt + "\n    string s = Tick::text();\n    " + loadIt + "\n"
                "    Tick::data = new int[7];\n    " + loadIt + "\n"
                "    s = s + \" \" + Tick::text();\n    unloadLibrary(\"TickLib\");\n    " + loadIt + "\n"
                "    return s + \" \" + Tick::text();\n", "import lib \"TickLib\";\n");
            requireRun(interp, start, projects.program(source, "TickLib"), "1/3 1/7 1/3");
        }

        const std::string kBaseSource =
            "class Base { public static int seven = 3 + 4; public static function get(): int { return Base::seven; } }\n";

        void checkDependencyOrder(ScriptInterpreter& interp, Start start)
        {
            TempProjects projects("init_order");
            const fs::path base = projects.library("BaseLib", kBaseSource);
            const fs::path top = projects.library("TopLib",
                "import lib \"BaseLib\";\n"
                "class Top { public static int value = Base::get() * 6; }\n", "libs", "BaseLib");
            interp.addLibrarySearchPath(base.parent_path().string());
            const std::string source = app(start,
                "    " + load(top) + "\n    int first = Top::value;\n"
                "    unloadLibrary(\"TopLib\"); unloadLibrary(\"BaseLib\");\n"
                "    " + load(top) + "\n    return \"\" + first + \" \" + Top::value;\n", "import lib \"TopLib\";\n");
            requireRun(interp, start, projects.program(source, "TopLib"), "42 42");
        }

        std::string failingSource(const std::string& className, const std::string& before = "")
        {
            return "import * from \"exceptions/Exception.mt\";\n"
                   "class " + className + "Error extends Exception {\n"
                   "  public constructor(string m) : super(m) { }\n}\n"
                   "class " + className + " {\n  public static int ready = 1;\n"
                   "  public static int value = " + className + "::make();\n"
                   "  public static function make(): int {\n    " + before + "\n"
                   "    throw new " + className + "Error(\"no value today\");\n  }\n"
                   "  public static function get(): int { return " + className + "::ready; }\n}\n";
        }

        void requireGone(ScriptInterpreter& interp, const std::string& library, const std::string& className)
        {
            require(!interp.getEnvironment()->isLibraryLoaded(library), library + " should not be loaded");
            require(interp.getEnvironment()->findClass(className) == nullptr, className + " should be gone");
        }

        // What else can go wrong is an error the script can catch, too.
        void checkOtherErrors(ScriptInterpreter& interp, Start start)
        {
            TempProjects projects("init_errors");
            const fs::path tick = projects.library("TickLib", kTickSource);
            const std::string source = app(start,
                "    string s = \"\";\n"
                "    try { loadLibrary(\"no/such.mtcLib\"); } catch (Exception e) { s = e.getMessage(); }\n"
                "    " + load(tick) + " unloadLibrary(\"TickLib\");\n"
                "    try { unloadLibrary(\"TickLib\"); } catch (RuntimeException e) { s = s + \"; \" + e.getMessage(); }\n"
                "    return s;\n", "import * from \"exceptions/RuntimeException.mt\";\n");
            requireRun(interp, start, projects.program(source),
                       "loadLibrary: file not found: no/such.mtcLib; "
                       "unloadLibrary: library 'TickLib' is not loaded");
        }

        // The error is caught in the function that loads; the same name can
        // be loaded again, in a version that works.
        void checkFailure(ScriptInterpreter& interp, Start start)
        {
            TempProjects projects("init_fail");
            const fs::path good = projects.library("FailLib",
                "class Fail { public static int value = 5; public static function get(): int { return Fail::value; } }\n");
            const fs::path bad = projects.library("FailLib", failingSource("Fail"), "bad");
            const std::string source = app(start,
                "    string s = \"\";\n    int local = 11;\n"
                "    for (int i = 0; i < 2; i++) {\n"
                "      try { " + load(bad) + " s = s + \"loaded\"; }\n"
                "      catch (Exception e) { s = s + e.getMessage() + \"; \"; }\n"
                "      finally { local = local + 1; }\n    }\n"
                "    " + load(good) + "\n    return s + local + \" \" + Fail::get();\n", "import lib \"FailLib\";\n");
            const std::string error = "loadLibrary failed: a static initializer of library 'FailLib' failed: "
                                      "FailError: no value today; ";
            requireRun(interp, start, projects.program(source, "FailLib"), error + error + "13 5");
            require(interp.getEnvironment()->findClass("FailError") == nullptr, "FailError should be gone");
        }

        // Nothing catches it: the program ends with the error.
        void checkUncaught(ScriptInterpreter& interp)
        {
            TempProjects projects("init_uncaught");
            const fs::path bad = projects.library("FailLib", failingSource("Fail"));
            std::string error = "no error";
            try
            {
                interp.runFromProgram(projects.program(app(Start::Script, "    " + load(bad) + "\n    return \"\";\n")));
            }
            catch (const std::exception& e)
            {
                error = e.what();
            }
            require(error.find("no value today") != std::string::npos, "unexpected error: " + error);
            requireGone(interp, "FailLib", "Fail");
        }

        // What the call loaded goes together: the dependency, too.
        void checkFailureAfterDependency(ScriptInterpreter& interp, Start start)
        {
            TempProjects projects("init_dependency");
            const fs::path base = projects.library("BaseLib", kBaseSource);
            const fs::path top = projects.library("TopLib", "import lib \"BaseLib\";\n" +
                failingSource("Top", "int seven = Base::get();"), "libs", "BaseLib");
            interp.addLibrarySearchPath(base.parent_path().string());
            requireRun(interp, start, projects.program(app(start, tryLoad(top))),
                       "loadLibrary failed: a static initializer of library 'TopLib' failed: "
                       "TopError: no value today");
            requireGone(interp, "TopLib", "Top");
            requireGone(interp, "BaseLib", "Base");
        }

        // A class the main program has too is the main program's: its state
        // stays, however the main program was started.
        void checkSharedClass(ScriptInterpreter& interp, Start start)
        {
            const std::string shared = "class Shared { public static int count = 1; }\n";
            TempProjects projects("init_shared");
            const fs::path library = projects.library("ShareLib", shared +
                "class Reader {\n  public static int seen = Shared::count;\n"
                "  public static function get(): int { return Reader::seen; }\n}\n");
            const std::string source = app(start,
                "    Shared::count = 50;\n    " + load(library) + "\n"
                "    return \"\" + Shared::count + \" \" +\n"
                "      Class::forName(\"Reader\").getMethod(\"get\", 0).invoke(null, new Object[0]).toString();\n",
                "import * from \"primitives/Int.mt\";\nimport * from \"reflect/Class.mt\";\n" + shared);
            requireRun(interp, start, projects.program(source), "50 50");
        }

        // The same when the program was compiled against the library: it has
        // the class before the library is loaded, and after it is gone.
        void checkSharedLinkedClass(ScriptInterpreter& interp, Start start)
        {
            const std::string shared = "class Shared { public static int count = 1; }\n";
            TempProjects projects("init_linked");
            const fs::path library = projects.library("ShareLib", shared +
                "class Reader { public static int seen = Shared::count; }\n");
            const std::string source = app(start,
                "    Shared::count = 50;\n    " + load(library) + "\n"
                "    string s = \"\" + Shared::count + \" \" + Reader::seen;\n    unloadLibrary(\"ShareLib\");\n"
                "    return s + \" \" + Shared::count;\n", "import lib \"ShareLib\";\n" + shared);
            requireRun(interp, start, projects.program(source, "ShareLib"), "50 50 50");
        }

        // An initializer that loads a library itself; when it fails
        // afterwards, what it loaded and depends on it goes with it.
        void checkNestedLoad(ScriptInterpreter& interp, Start start)
        {
            TempProjects projects("init_nested");
            const std::string outerName = "OuterLib";
            projects.library(outerName, "class Outer { public static int one = 1; }\n");
            const fs::path inner = projects.library("InnerLib",
                "import lib \"OuterLib\";\nclass Inner { public static int two = Outer::one + 1; }\n", "libs", outerName);
            const fs::path tick = projects.library("TickLib", kTickSource);
            const std::string loads = load(inner) + " " + load(tick);
            const fs::path good = projects.library(outerName,
                "class Outer {\n  public static int one = 1;\n  public static int size = Outer::start();\n"
                "  public static function start(): int { " + loads + " return 9; }\n}\n", "good");
            const fs::path bad = projects.library(outerName, "import * from \"exceptions/Exception.mt\";\n"
                "class Outer {\n  public static int one = 1;\n  public static int size = Outer::start();\n"
                "  public static function start(): int { " + loads + " throw new Exception(\"late\"); }\n}\n", "bad");
            const std::string source = app(start,
                "    string s = \"\";\n    try { " + load(bad) + " } catch (Exception e) { s = \"failed \"; }\n"
                "    " + load(good) + "\n    return s + Outer::size + \" \" + Inner::two;\n",
                "import lib \"InnerLib\";\n");
            requireRun(interp, start, projects.program(source, "InnerLib"), "failed 9 2");
        }

        // A main class whose parent arrived with the failed library waits for
        // it again, and inherits from the one loaded next.
        void checkSubclassInMain(ScriptInterpreter& interp)
        {
            TempProjects projects("init_subclass");
            const auto parent = [](const std::string& number, const std::string& start) {
                return "import * from \"exceptions/Exception.mt\";\n"
                       "class Parent {\n  public static int start = Parent::make();\n  public constructor() { }\n"
                       "  public function number(): int { return " + number + "; }\n"
                       "  public static function make(): int { " + start + " }\n}\n";
            };
            const fs::path good = projects.library("ParentLib", parent("8", "return 1;"));
            const fs::path bad = projects.library("ParentLib", parent("9", "throw new Exception(\"no\");"), "bad");
            const std::string source = app(Start::Script,
                "    string s = \"\";\n    try { " + load(bad) + " } catch (Exception e) { s = \"failed \"; }\n"
                "    " + load(good) + "\n    return s + new Child().number();\n",
                "import lib \"ParentLib\";\nclass Child extends Parent { public constructor() : super() { } }\n");
            requireRun(interp, Start::Script, projects.program(source, "ParentLib"), "failed 8");
        }

        value::Value sharedPromise(void* userData, environment::NativeContext&, std::span<const value::Value>)
        {
            const auto& promise = *static_cast<std::shared_ptr<value::AsyncPromiseValue>*>(userData);
            return value::Value(std::static_pointer_cast<value::PromiseValue>(promise));
        }

        std::shared_ptr<value::AsyncPromiseValue> registerPromise(ScriptInterpreter& interp,
                                                                  std::shared_ptr<value::AsyncPromiseValue>& slot)
        {
            slot = std::make_shared<value::AsyncPromiseValue>();
            interp.getEnvironment()->getNativeRegistry()->registerNativeFunction(
                "__native__myt719_wait", {&slot, sharedPromise});
            return slot;
        }

        // An initializer cannot wait: its library would be used before it is
        // ready. The script's own frames stay where they are.
        void checkAwaitInInitializer(ScriptInterpreter& interp, Start start)
        {
            std::shared_ptr<value::AsyncPromiseValue> promise;
            registerPromise(interp, promise);
            interp.getVM()->ensureEventLoop();
            TempProjects projects("init_await");
            const fs::path library = projects.library("WaitLib",
                "import * from \"primitives/Int.mt\";\n"
                "class Wait {\n  public static Promise<Int> value = Wait::make();\n"
                "  public static function async make(): Promise<Int> {\n"
                "    await __native__myt719_wait();\n    return new Int(1);\n  }\n}\n");
            requireRun(interp, start, projects.program(app(start, tryLoad(library))),
                       "loadLibrary failed: a static initializer of library 'WaitLib' failed: Runtime error: "
                       "Static initializer of class 'Wait' awaits a promise that is not settled");
            // The error names the place in the library, not the caller's.
            const value::Value again = interp.callStaticMethod("App", "run", {});
            const std::string text = value::isAnyString(again) ? std::string(value::asStringView(again)) : "no string";
            require(text.find("WaitLib_libs") != std::string::npos && text.find("Source.mt:5:") != std::string::npos,
                    "the error should name the await, got: " + text);
            requireGone(interp, "WaitLib", "Wait");
            promise->resolve(std::monostate{});
        }

        // An async call the failed initializer began waits still; it is
        // rejected when its promise settles, and does not run on.
        void checkAsyncCallOfFailed(ScriptInterpreter& interp)
        {
            std::shared_ptr<value::AsyncPromiseValue> promise;
            registerPromise(interp, promise);
            TempProjects projects("init_async");
            const fs::path library = projects.library("BeginLib", "import * from \"reflect/Class.mt\";\n" + failingSource("Begin",
                "Class::forName(\"Task\").getMethod(\"work\", 0).invoke(null, new Object[0]);") +
                "class Task {\n  public static function async work(): Promise<void> {\n"
                "    await __native__myt719_wait();\n    print(\"must not run\");\n  }\n}\n");
            const std::string error = "loadLibrary failed: a static initializer of library 'BeginLib' failed: "
                                      "BeginError: no value today";
            requireRun(interp, Start::Exe, projects.program(app(Start::Exe, tryLoad(library))), error);
            requireGone(interp, "BeginLib", "Task");
            promise->resolve(std::monostate{});
            requireRun(interp, Start::Exe, projects.program(app(Start::Exe, tryLoad(library))), error);
        }

        // The load runs inside compiled code, whose loop goes on after it.
        void checkCompiledCaller(ScriptInterpreter& interp, Start start)
        {
            TempProjects projects("init_compiled");
            const fs::path tick = projects.library("TickLib", kTickSource);
            const fs::path bad = projects.library("FailLib", failingSource("Fail"));
            const std::string source = app(start,
                "    int t = 0;\n    for (int i = 0; i < 4000; i++) { t = t + App::step(i); }\n    return \"\" + t;\n  }\n"
                "  public static function step(int i): int {\n"
                "    if (i % 500 != 499) { return 1; }\n"
                "    int r = 0;\n    " + load(tick) + "\n    r = Tick::runs * 1000;\n"
                "    try { " + load(bad) + " } catch (Exception e) { r = r + 10000; }\n"
                "    unloadLibrary(\"TickLib\");\n    return r;\n", "import lib \"TickLib\";\n");
            requireRun(interp, start, projects.program(source, "TickLib"), "91992");
        }
    }

    void LibraryTestSuite::setupLoadInitializerTests()
    {
        const std::vector<std::pair<std::string, void (*)(ScriptInterpreter&, Start)>> both = {
            {"Once per load, before use", checkOnce},
            {"Dependencies first", checkDependencyOrder},
            {"A failing one is caught", checkFailure},
            {"Other errors are caught too", checkOtherErrors},
            {"A failing one unloads the dependencies", checkFailureAfterDependency},
            {"A class of the main program keeps its state", checkSharedClass},
            {"A shared class of a linked library", checkSharedLinkedClass},
            {"One that loads libraries", checkNestedLoad},
            {"One that awaits", checkAwaitInInitializer},
            {"In compiled code", checkCompiledCaller},
        };
        for (const auto& [name, check] : both)
        {
            addInterpreterCallbackTest("MYT-719 loadLibrary initializers: " + name + " (exe)", "",
                [check](ScriptInterpreter& interp) { check(interp, Start::Exe); });
            addInterpreterCallbackTest("MYT-719 loadLibrary initializers: " + name + " (.mtc)", "",
                [check](ScriptInterpreter& interp) { check(interp, Start::Script); });
        }
        addInterpreterCallbackTest("MYT-719 loadLibrary initializers: A failing one ends the program", "", checkUncaught);
        addInterpreterCallbackTest("MYT-719 loadLibrary initializers: A main subclass waits again", "", checkSubclassInMain);
        addInterpreterCallbackTest("MYT-719 loadLibrary initializers: An async call of a failed one", "", checkAsyncCallOfFailed);
    }
}

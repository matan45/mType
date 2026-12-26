#include "ControlFlowTestSuite.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include "../testFramework/TempProjects.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/jit/JitCodeCache.hpp"
#include "../../vm/jit/JitProfiler.hpp"
#include "../../vm/jit/LoopProfiler.hpp"
#include "../../vm/jit/OSRManager.hpp"
#include "../../vm/profiler/ProfilerContext.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-738: wrong results of compiled code, and the loop and function shapes the
// JIT used to refuse because of them.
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

        // A program of one refused shape: the functions that have to be
        // compiled, and how many of its loops while they run.
        struct ShapeProgram
        {
            std::string name;
            std::string file;
            std::vector<std::string> functions;
            size_t loops;
        };

        const std::vector<ShapeProgram> kShapes = {
            {"A Chain Of Conditions", "jitShapeOrChainInLoop", {"Cursor::skipBlanks/int[]", "count/int"}, 3},
            {"Several Returns Of Objects", "jitEarlyBoxedReturns", {"find/Node,int", "pair/int", "text/int", "any/int"}, 5},
            {"A Dead Store Of An Index", "jitShapeDeadStoreIndex", {"indexOf/int[],int"}, 4},
            {"A Global Array", "jitShapeGlobalArrayInLoop", {"push/int", "pop"}, 3},
            {"Calls In A Branch", "jitShapeCallsInBranch", {"fill/int"}, 4},
            {"A Throw", "jitThrowFromCompiledLoop", {}, 2},
            {"A Return In An Async Function", "jitReturnFromAsyncLoop", {}, 4},
            {"Static Fields", "jitStaticFields", {"everyKind/int", "Base::note/int$static"}, 3},
            {"A String Of Many Parts", "jitStringBuild", {"numbers/int,float,bool", "nested/int", "manyParts/int,float,string"}, 2},
            {"A Try Statement Before It", "jitLoopAfterTryCatch", {}, 5},
            {"A For-Each Or A Constructor Call Before It", "jitLoopAfterForEach", {}, 6},
            {"A Return Out Of A For-Each", "jitForEachReturn",
             {"find/Range,int", "findPair/Range,Range,int", "findInList/ArrayList<Int>,int", "findInLinked/LinkedList<Int>,int"}, 3},
            {"Code That Is Never Reached", "jitCodeNeverReached",
             {"returnInFor/int", "returnInBoth/int", "breakInFor/int", "endInWhile/int", "endInForEach/int",
              "endInSwitch/int", "tailCalls/int,int", "throwInFor/int", "leaveEarly/int[],int", "callsSmall/int,Small"}, 4},
        };

        // MYT-754: exceptions in compiled code.
        const std::vector<ShapeProgram> kExceptions = {
            {"A Call That Throws", "jitThrowFromCalledCode", {"step/Counter,int", "half/int", "descend/int"}, 0},
            {"A Call That Overwrites Its Arguments And Throws", "jitThrowWithTakenArguments",
             {"arg/int", "round/int", "Pair::pick/Node,Node,int", "Pair::st/Node,Node,int$static"}, 1},
            {"Try Statements", "jitTryCatchFinally",
             {"whichCatch/int", "operandsBefore/int,int", "firstAndLast/int", "throwInFinally/int", "returnInFinally/int",
              "breakInFinally/int", "emptyFinally/int", "throwInCatch/int", "objects/int,int", "methods/int", "deep/int"}, 0},
            {"Loops Around And Inside A Try", "jitTryInLoops", {}, 5},
            {"Stack Traces Of Caught Exceptions", "jitTryStackTraces", {"traceOf/int", "rethrown/int"}, 0},
            {"Calls Inside A Try", "jitCallsInsideTry",
             {"inCallee/int", "inThird/int", "inNested/int", "inObjects/int"}, 3},
            {"A Finally Of A Try That Raises Nothing", "jitFinallyNothingRaised",
             {"plain/int", "withCatch/int", "returned/int", "returnedText/int", "nested/int", "endsInFinally/int", "loops/int"}, 3},
        };

        std::string repeated(const std::string& type, size_t count)
        {
            std::string types = type;
            for (size_t i = 1; i < count; ++i) types += "," + type;
            return types;
        }

        // MYT-754: calls the JIT used to refuse. It had room for 16 arguments and
        // took no object from a call in a function that has none itself.
        const std::vector<ShapeProgram> kCalls = {
            {"More Than 16 Arguments", "jitManyArguments",
             {"addHalves/" + repeated("int", 17), "Sums::of/" + repeated("int", 17) + "$static",
              "mixed/" + repeated("int,float,string,bool,Item", 8), "count/" + repeated("int", 20)}, 10},
            {"More Than 16 Array Dimensions", "jitManyDimensions", {}, 2},
            {"Object Results In A Function Of Ints", "jitObjectResultInIntFunction", {"objectResult/int", "textResult/int"}, 1},
        };

        // Fixtures other suites compare the output of, with the code each is
        // about. Loops of which a lambda assigns a variable, and those in the
        // body of a lambda, stay in the interpreter.
        const std::string kFixtures = "mType/tests/testFiles/";
        const std::vector<ShapeProgram> kOfOtherSuites = {
            {"Lambda Calls By Name", "lambda/pass/myt745LambdaCallByName", {"run/Op,Op,Named,int"}, 1},
            {"Refused Field Sets", "reflection/pass/myt745FieldSetErrorsHot", {"store/Field,Holder,int"}, 1},
            {"Compound Assignment Targets", "arrays/pass/compoundTargetHotLoops", {}, 4},
            {"Casts Of Type Parameters", "cast/pass/castOpenArgumentsHotLoop", {"weigh/Object,Object", "Cell::weigh/Object"}, 1},
            {"Keys Of The Native Stores", "collections/pass/myt745NativeStoreKeys", {}, 6},
            {"Length Of A Reassigned Array", "controlFlow/pass/jitArrayLengthAfterReassign", {}, 1},
            {"Boxed Values As Raw Operands", "controlFlow/pass/jitBoxedValueAsRawOperand", {}, 3},
            {"Float Object Comparisons", "controlFlow/pass/jitFloatBoxComparisons", {}, 2},
            {"For-Each Over A Subclass Of ArrayList", "controlFlow/pass/jitForEachSubclassOfArrayList", {}, 1},
            {"Static Fields In Inlined Callees", "controlFlow/pass/jitStaticFieldInInlinedCallee", {}, 1},
            {"Stream Pipelines", "controlFlow/pass/jitStreamPipelineSizes",
             {"filtered/ArrayList<Int>", "lastOnly/ArrayList<Int>", "distinct/ArrayList<Int>", "nested/ArrayList<Int>"}, 1},
            {"Loops Of A Script With Many Variables", "controlFlow/pass/jitLoopOfManyVariables", {}, 8},
            {"Functions That Create Lambdas", "lambda/pass/jitLambdaCreation",
             {"plus/int", "assignedLater/int", "eachRound/int", "nested/int", "readInLoop/int", "recursive/int",
              "inHandlers/int", "ofEveryKind/int,float,bool,string", "Box::adder/int", "Holder::holds/Object"}, 5},
        };

        // The output tests pass too when the JIT refuses a function again and
        // the interpreter runs it; this check does not.
        void requireCompiled(ScriptInterpreter& interp, const ShapeProgram& shape, const std::string& path, bool everyLoop)
        {
            const auto vm = interp.getVM();
            if (vm->isJitEnabled())
            {
                // The counts of kShapes hold for these, whatever
                // --jit-threshold and --osr-threshold say.
                vm->getJitProfiler()->setHotThreshold(100);
                vm->getOSRManager()->getLoopProfiler().setOsrThreshold(500);
            }
            interp.runScript(path);
            if (!vm->isJitEnabled())
                return;  // the --no-jit pass: running the script is the check

            for (const auto& function : shape.functions)
                require(vm->getJitCodeCache()->contains(vm->getProgram()->id(), function),
                        function + " should be compiled");

            size_t compiled = 0;
            for (const auto& [id, profile] : vm->getOSRManager()->getLoopProfiler().getProfiles())
            {
                require(!everyLoop || !profile.osrFailed, "a loop failed to compile: " +
                        std::string(vm::jit::osrBailoutReasonName(profile.bailoutReason)));
                compiled += profile.osrCompiled ? 1 : 0;
            }
            require(compiled >= shape.loops, "compiled loops: expected " + std::to_string(shape.loops) + ", got " +
                                             std::to_string(compiled));
        }

        const std::string kMeterLibrary =
            "class Meter {\n"
            "  private static int total = 0;\n"
            "  public static int step = 1;\n"
            "  public static function tick(): int { Meter::total = Meter::total + Meter::step; return Meter::total; }\n"
            "  public static function run(int n): int {\n"
            "    int t = 0;\n"
            "    for (int i = 0; i < n; i++) { t = t + weigh(i); }\n"
            "    return t;\n  }\n}\n"
            "function weigh(int i): int { return Meter::step * i; }\n";

        const std::string kMeterProgram =
            "import lib \"MeterLib\";\n"
            "class App {\n"
            "  public static function run(int n): int {\n"
            "    int t = 0;\n"
            "    for (int i = 0; i < n; i++) { Meter::step = i % 3 + 1; t = t + Meter::tick() + scaled(i); }\n"
            "    return t;\n  }\n}\n"
            "function scaled(int i): int { return Meter::step + i; }\n";

        // A library with functions of more than 16 parameters, called from its
        // own loop and from one of the program.
        const std::string kWideParameters =
            "(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j, int k, int l, int m, int n, int o, int p, string q)";
        const std::string kWideArguments = "(i, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, \"q\")";
        const std::string kWideSum = "a + b + c + d + e + f + g + h + i + j + k + l + m + n + o + p";

        const std::string kWideLibrary =
            "import * from \"primitives/String.mt\";\n"
            "class Wide {\n  public int sum;\n"
            "  public constructor" + kWideParameters + " { this.sum = " + kWideSum + " + q.length(); }\n"
            "  public function add" + kWideParameters + ": int { return this.sum + " + kWideSum + "; }\n"
            "  public static function of" + kWideParameters + ": int { return " + kWideSum + " + q.length(); }\n"
            "  public static function run(int n): int {\n    int t = 0;\n"
            "    for (int i = 0; i < n; i++) { t = t + Wide::of" + kWideArguments + " + wide" + kWideArguments + "; }\n"
            "    return t;\n  }\n}\n"
            "function wide" + kWideParameters + ": int { return " + kWideSum + "; }\n";

        const std::string kWideProgram =
            "import lib \"WideLib\";\n"
            "class App {\n  public static function run(int n): int {\n    int t = 0;\n"
            "    for (int i = 0; i < n; i++) {\n"
            "      Wide w = new Wide" + kWideArguments + ";\n"
            "      t = t + w.add" + kWideArguments + " + Wide::of" + kWideArguments + " + wide" + kWideArguments + ";\n    }\n"
            "    return t;\n  }\n}\n";

        void requireCall(ScriptInterpreter& interp, const std::string& className, int64_t expected)
        {
            const value::Value result = interp.callStaticMethod(className, "run", {value::Value(int64_t{2000})});
            require(value::isInt(result), className + "::run should return an int");
            require(value::asInt(result) == expected, className + "::run: expected " + std::to_string(expected) +
                                                      ", got " + std::to_string(value::asInt(result)));
        }

        // The loops of the program and of the library inline a function that
        // reads a static field of the library's class.
        void checkLibraryStatics(ScriptInterpreter& interp)
        {
            TempProjects projects("jitstatics");
            const auto library = projects.library("MeterLib", kMeterLibrary);
            loadWithLibraries(interp, projects.program(kMeterProgram, "MeterLib"), {library});
            requireCall(interp, "App", 6003665);
            requireCall(interp, "Meter", 3998000);
        }

        void checkLibraryWithManyParameters(ScriptInterpreter& interp)
        {
            TempProjects projects("jitwide");
            const auto library = projects.library("WideLib", kWideLibrary);
            loadWithLibraries(interp, projects.program(kWideProgram, "WideLib"), {library});
            // Each call adds i + 120, two of the four in the program and one of
            // the two in the library one more.
            requireCall(interp, "App", 4 * (1999000 + 2000 * 120) + 2 * 2000);
            requireCall(interp, "Wide", 2 * (1999000 + 2000 * 120) + 2000);
            const auto vm = interp.getVM();
            if (!vm->isJitEnabled()) return;
            for (const auto& [id, profile] : vm->getOSRManager()->getLoopProfiler().getProfiles())
                require(!profile.osrFailed, "a loop failed to compile: " +
                        std::string(vm::jit::osrBailoutReasonName(profile.bailoutReason)));
        }
    }

    namespace
    {
        // `"x" + d + d + ...`, the operands of which are on the stack together.
        // (An empty text in front would be left out.)
        std::string longChain(size_t operands)
        {
            std::string chain = "\"x\"";
            for (size_t i = 1; i < operands; ++i) chain += " + d";
            return "import * from \"primitives/String.mt\";\n"
                   "class App {\n"
                   "  public static function text(int n): string { int d = n % 10; return " + chain + "; }\n"
                   "  public static function run(int n): int {\n"
                   "    int t = 0;\n"
                   "    for (int i = 0; i < n; i++) {\n"
                   "      string s = App::text(i);\n"
                   "      if (s.length() == " + std::to_string(operands) + " && s.endsWith(\"\" + i % 10)) { t = t + 1; }\n"
                   "    }\n"
                   "    return t;\n  }\n}\n";
        }

        // A compiled frame has room for 256 operands: a longer chain stays in
        // the interpreter.
        void checkLongChains(ScriptInterpreter& interp)
        {
            TempProjects projects("jitchains");
            for (const size_t operands : {200, 256, 257, 700})
            {
                loadWithLibraries(interp, projects.program(longChain(operands)), {});
                requireCall(interp, "App", 2000);
                const auto vm = interp.getVM();
                if (vm->isJitEnabled())
                    require(vm->getJitCodeCache()->contains(vm->getProgram()->id(), "App::text/int$static") == (operands <= 256),
                            "a chain of " + std::to_string(operands) + " operands should " +
                                (operands <= 256 ? "" : "not ") + "be compiled");
                interp.resetForRebuild();
            }
        }
    }

    namespace
    {
        // A runtime error is not an exception: it passes `catch` and `finally`,
        // in compiled code too.
        void checkRuntimeErrorInTry(ScriptInterpreter& interp)
        {
            TempProjects projects("jittry");
            loadWithLibraries(interp, projects.program(
                "import * from \"exceptions/Exception.mt\";\n"
                "class App {\n"
                "  public static int handled = 0;\n"
                "  public static function divide(int a, int b): int {\n"
                "    try { return a / b; }\n"
                "    catch (Exception e) { App::handled = App::handled + 1000000; return 0; }\n"
                "    finally { App::handled = App::handled + 1; }\n  }\n"
                "  public static function run(int n): int {\n"
                "    for (int i = App::handled; i < n; i++) { divide(i, 1); }\n"
                "    return App::handled;\n  }\n}\n"), {});
            requireCall(interp, "App", 2000);
            bool failed = false;
            try
            {
                interp.callStaticMethod("App", "divide", {value::Value(int64_t{1}), value::Value(int64_t{0})});
            }
            catch (const std::exception& e)
            {
                failed = std::string(e.what()).find("ivision by zero") != std::string::npos;
            }
            require(failed, "a division by zero should leave the try statement");
            requireCall(interp, "App", 2000);
            const auto vm = interp.getVM();
            require(!vm->isJitEnabled() || vm->getJitCodeCache()->contains(vm->getProgram()->id(), "App::divide/int,int$static"),
                    "App::divide should be compiled");
        }
    }

    namespace
    {
        // The machine code of a loop, in a function with `others` more variables.
        size_t codeOfLoop(ScriptInterpreter& interp, TempProjects& projects, size_t others)
        {
            std::string declared;
            std::string used = "0";
            for (size_t i = 0; i < others; ++i)
            {
                const std::string name = "v" + std::to_string(i);
                declared += "    int " + name + " = n + " + std::to_string(i) + ";\n";
                used += " + " + name;
            }
            loadWithLibraries(interp, projects.program(
                "class App {\n  public static function run(int n): int {\n    int t = 0;\n" + declared +
                "    for (int i = 0; i < n; i++) { t = t + i % 3; }\n"
                "    return n < 0 ? " + used + " : t;\n  }\n}\n"), {});
            requireCall(interp, "App", 1999);
            const auto vm = interp.getVM();
            const size_t bytes = vm->isJitEnabled()
                ? vm->getJitCodeCache()->getRuntime().allocator().statistics().used_size() : 0;
            require(bytes > 0 || !vm->isJitEnabled(), "the loop should be compiled");
            interp.resetForRebuild();
            return bytes;
        }

        // The code of each loop used to load and store every variable of its
        // frame: compiling the 800 loops of a script took ten seconds.
        void checkLoopCodeSize(ScriptInterpreter& interp)
        {
            TempProjects projects("jitloops");
            const size_t alone = codeOfLoop(interp, projects, 0);
            const size_t amongMany = codeOfLoop(interp, projects, 200);
            require(amongMany <= alone + 1024, "a loop among 200 other variables needs " + std::to_string(amongMany) +
                                               " bytes of code, alone " + std::to_string(alone));
        }

        // Every call is in the profile, whichever tier runs the caller and the
        // function. (Inlined calls are not.)
        void checkProfiledCalls(ScriptInterpreter& interp)
        {
            struct Profiling
            {
                Profiling() { vm::profiler::ProfilerContext::initialize(vm::profiler::ProfilerMode::LIGHT); }
                ~Profiling() { vm::profiler::ProfilerContext::shutdown(); }
            } profiling;
            TempProjects projects("jitprofile");
            loadWithLibraries(interp, projects.program(
                "function inner(int i): int { try { return i % 3; } finally { int unused = i; } }\n"
                "function outer(int i): int { try { return inner(i); } finally { int unused = i; } }\n"
                "class App {\n  public static function run(int n): int {\n    int t = 0;\n"
                "    for (int i = 0; i < n; i++) { t = t + outer(i); }\n    return t;\n  }\n}\n"), {});
            requireCall(interp, "App", 1999);
            const auto& profiles = vm::profiler::ProfilerContext::getInstance().getFunctionProfiles();
            for (const std::string name : {"inner/int", "outer/int"})
            {
                const auto profile = profiles.find(name);
                const uint64_t calls = profile == profiles.end() ? 0 : profile->second.callCount;
                require(calls == 2000, name + ": expected 2000 profiled calls, got " + std::to_string(calls));
            }
        }
    }

    void ControlFlowTestSuite::addCompiledCodeTests()
    {
        addOutputVerificationTest("MYT-738 Float Object Comparisons In Compiled Code",
                                  passPath + "jitFloatBoxComparisons.mt");
        addOutputVerificationTest("MYT-738 Compiled For-Each Over A Subclass Of ArrayList",
                                  passPath + "jitForEachSubclassOfArrayList.mt");
        addOutputVerificationTest("MYT-738 Static Fields In Inlined Callees",
                                  passPath + "jitStaticFieldInInlinedCallee.mt");
        addOutputVerificationTest("MYT-738 Boxed Ints And Bools As Indexes, Sizes And Conditions",
                                  passPath + "jitBoxedValueAsRawOperand.mt");
        addOutputVerificationTest("MYT-738 Array Length After A Loop Reassigns The Array",
                                  passPath + "jitArrayLengthAfterReassign.mt");
        addOutputVerificationTest("MYT-738 Stream Pipelines Of Every Size In Compiled Code",
                                  passPath + "jitStreamPipelineSizes.mt");
        for (const auto& shape : kShapes)
        {
            const std::string path = passPath + shape.file + ".mt";
            addOutputVerificationTest("MYT-738 Compiled Loop With " + shape.name, path);
            addInterpreterCallbackTest("MYT-738 Stays Compiled: " + shape.name, "",
                [shape, path](ScriptInterpreter& interp) { requireCompiled(interp, shape, path, true); });
        }
        for (const auto& shape : kCalls)
        {
            const std::string path = passPath + shape.file + ".mt";
            addOutputVerificationTest("MYT-754 " + shape.name + " In Compiled Code", path);
            addMtcRoundTripTest("MYT-754 " + shape.name + " In Compiled Code (.mtc)", path);
            addInterpreterCallbackTest("MYT-754 Is Compiled: " + shape.name, "",
                [shape, path](ScriptInterpreter& interp) { requireCompiled(interp, shape, path, true); });
        }
        addInterpreterCallbackTest("MYT-754 More Than 16 Arguments (.mtcLib)", "", checkLibraryWithManyParameters);
        addOutputVerificationTest("MYT-754 Compiled Loops Of A Script With Many Variables", passPath + "jitLoopOfManyVariables.mt");
        addMtcRoundTripTest("MYT-754 Compiled Loops Of A Script With Many Variables (.mtc)",
                            passPath + "jitLoopOfManyVariables.mt");
        addInterpreterCallbackTest("MYT-754 A Loop Is Compiled For Its Own Variables", "", checkLoopCodeSize);
        addInterpreterCallbackTest("MYT-754 Calls Of Compiled Functions Are Profiled", "", checkProfiledCalls);
        for (const std::string file : {"constantTextInBodies", "deadCodeInBodies"})
        {
            addOutputVerificationTest("MYT-754 " + file, passPath + file + ".mt");
            addMtcRoundTripTest("MYT-754 " + file + " (.mtc)", passPath + file + ".mt");
        }
        for (const auto& shape : kExceptions)
        {
            const std::string path = passPath + shape.file + ".mt";
            addOutputVerificationTest("MYT-754 " + shape.name + " In Compiled Code", path);
            addMtcRoundTripTest("MYT-754 " + shape.name + " In Compiled Code (.mtc)", path);
            addInterpreterCallbackTest("MYT-754 Is Compiled: " + shape.name, "",
                [shape, path](ScriptInterpreter& interp) { requireCompiled(interp, shape, path, false); });
        }
        addOutputVerificationTest("MYT-754 Objects On The Frame Over A Compiled Call", passPath + "jitStackScopesOverCall.mt");
        addInterpreterCallbackTest("MYT-754 A Runtime Error Passes A Compiled Try", "", checkRuntimeErrorInTry);
        for (const auto& shape : kOfOtherSuites)
        {
            const std::string path = kFixtures + shape.file + ".mt";
            addInterpreterCallbackTest("MYT-745 Is Compiled: " + shape.name, "",
                [shape, path](ScriptInterpreter& interp) { requireCompiled(interp, shape, path, false); });
        }
        addInterpreterCallbackTest("MYT-738 Static Fields Of A Library Class (.mtcLib)", "", checkLibraryStatics);
        addOutputVerificationTest("MYT-738 Static Fields Bound By Name", passPath + "staticFieldBindings.mt");
        addMtcRoundTripTest("MYT-738 Static Fields Bound By Name (.mtc)", passPath + "staticFieldBindings.mt");
        addMtcRoundTripTest("MYT-738 A String Of Many Parts (.mtc)", passPath + "jitStringBuild.mt");
        addMtcRoundTripTest("MYT-738 Compiled Loop With Code That Is Never Reached (.mtc)", passPath + "jitCodeNeverReached.mt");
        addOutputVerificationTest("MYT-738 A Loop In A Finally Block", passPath + "jitLoopInFinally.mt");
        addMtcRoundTripTest("MYT-738 A Loop In A Finally Block (.mtc)", passPath + "jitLoopInFinally.mt");
        addOutputVerificationTest("MYT-738 A Loop Inside Another Statement Of A Finally Block", passPath + "jitNestedLoopInFinally.mt");
        addMtcRoundTripTest("MYT-738 A Loop Inside Another Statement Of A Finally Block (.mtc)",
                            passPath + "jitNestedLoopInFinally.mt");
        addOutputVerificationTest("MYT-738 A Return Closes The Iterator Of A For-Each", passPath + "forEachReturnClosesIterator.mt");
        addMtcRoundTripTest("MYT-738 A Return Closes The Iterator Of A For-Each (.mtc)",
                            passPath + "forEachReturnClosesIterator.mt");
        addInterpreterCallbackTest("MYT-738 Long Chains Of String Operands", "", checkLongChains);
    }
}

#include "ScriptApiNativeTestSuite.hpp"
#include <cstdint>

#include "../../services/ScriptAPI.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"
#include "../../value/ValueShim.hpp"
#include "../../errors/ObjectException.hpp"
#include "../../errors/ClassNotFoundException.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/UserException.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../reflection/ReflectionNatives.hpp"
#include "../../reflection/core/ReflectionContext.hpp"
#include "../../constants/StdlibContract.hpp"
#include "../../value/ObjectInstance.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

namespace tests::testSuite
{
    using namespace testFramework;
    using services::ScriptAPI;
    using services::api::Class;

    namespace
    {
        // Small helper — throws std::runtime_error with `msg` when `cond`
        // is false. The NATIVE_CALLBACK runner catches std::exception and
        // fails the test with the message.
        void require(bool cond, const std::string& msg)
        {
            if (!cond)
            {
                throw std::runtime_error(msg);
            }
        }

        // Committed bootstrap file shared by every native test — see
        // mType/tests/testFiles/scriptapi/bootstrap.mt for the source.
        // Running it as a real file (instead of a temp copy) lets its
        // relative imports resolve correctly.
        const std::string kBootstrap =
            "mType/tests/testFiles/scriptapi/bootstrap.mt";

        const std::string kStaticFinalInterop =
            "mType/tests/testFiles/scriptapi/staticFinalInterop.mt";

        const std::string kMyt612Functions =
            "mType/tests/testFiles/scriptapi/myt612Functions.mt";

        const std::string kMyt552HostCalls =
            "mType/tests/testFiles/scriptapi/myt552HostCallsUnwrapped.mt";

        // MYT-552: `call` throws the script's own IllegalStateException.
        template <class Call>
        void requireOwnException(Call&& call, const std::string& what)
        {
            try
            {
                call();
            }
            catch (const errors::UserException& e)
            {
                require(e.getExceptionTypeName() == "IllegalStateException",
                        what + " should throw the script's IllegalStateException, got " + e.getExceptionTypeName());
                return;
            }
            throw std::runtime_error(what + " threw nothing");
        }

        // MYT-538: two builds of one script; only the name of Foo's field
        // differs (firstBuild / secondBuild).
        const std::string kMyt538FooFirst =
            "mType/tests/testFiles/scriptapi/myt538ReflectFooFirst.mt";
        const std::string kMyt538FooSecond =
            "mType/tests/testFiles/scriptapi/myt538ReflectFooSecond.mt";
        const std::string kMyt544Interface =
            "mType/tests/testFiles/scriptapi/myt544InterfaceMirror.mt";

        // MYT-549: two builds of one script; only Target.answer's result differs.
        const std::string kMyt549First = "mType/tests/testFiles/scriptapi/myt549TargetFirst.mt";
        const std::string kMyt549Second = "mType/tests/testFiles/scriptapi/myt549TargetSecond.mt";

        // `source` compiled by an interpreter of its own and read back from
        // its .mtc: a program that has never run, as a host loads one.
        vm::bytecode::BytecodeProgram compileAfresh(const std::string& source)
        {
            namespace fs = std::filesystem;
            // A name of its own: two test processes may run at once.
            const fs::path mtc = fs::temp_directory_path() /
                                 ("scriptapi_rebuild_" + fs::path(source).stem().string() + "_" +
                                  std::to_string(std::random_device{}()) + ".mtc");
            {
                services::ScriptInterpreter compiler;
                compiler.compileToFile(source, mtc.string());
            }
            std::ifstream in(mtc, std::ios::binary);
            require(in.good(), "could not read back " + mtc.string());
            vm::bytecode::BytecodeProgram program = vm::bytecode::BytecodeProgram::deserialize(in);
            in.close();
            std::error_code ignored;
            fs::remove(mtc, ignored);
            return program;
        }

        // MYT-555: the raw reflection id a mirror carries (its _nativeHandle):
        // lib/reflect has no getNativeHandle(), so a host reads the field.
        value::Value mirrorIdOf(const value::Value& mirror)
        {
            require(value::isAnyObject(mirror), "expected a reflection mirror");
            return value::asObjectInstanceRaw(mirror)->getFieldValue(constants::stdlib::reflect::NATIVE_HANDLE);
        }

        // The raw id of Foo's mirror, for the host to keep across a rebuild
        // or to pass to another interpreter.
        value::Value fooHandleOf(services::ScriptInterpreter& interp)
        {
            return mirrorIdOf(interp.callFunction("fooClass"));
        }

        std::string stringOf(const value::Value& value)
        {
            require(value::isAnyString(value), "expected a string result");
            return std::string(value::asStringView(value));
        }

        // The message `fn` throws, or "" when it returns.
        template <typename Fn>
        std::string errorOf(Fn&& fn)
        {
            try
            {
                fn();
            }
            catch (const std::exception& e)
            {
                return e.what();
            }
            return "";
        }

        // MYT-538 / MYT-540: a handle minted by one interpreter, passed to
        // another, must not resolve there. With one process-wide registry
        // the second interpreter reflected on the first one's Foo.
        void checkForeignHandleRejected()
        {
            services::ScriptInterpreter alpha;
            alpha.parseAndRegisterClasses(kMyt538FooFirst);
            services::ScriptInterpreter beta;
            beta.parseAndRegisterClasses(kMyt538FooSecond);
            const value::Value alphaHandle = fooHandleOf(alpha);
            std::string resolved;
            const std::string error = errorOf([&] {
                resolved = stringOf(beta.callFunction("firstFieldOfHandle", {alphaHandle}));
            });
            require(!error.empty(),
                    "MYT-540: the second interpreter resolved the first interpreter's handle (to field '" +
                        resolved + "')");
            require(error.find("belongs to another interpreter") != std::string::npos,
                    "MYT-540: a foreign handle should be rejected as another interpreter's, got: " + error);
        }

        // MYT-540: the reflection context the interpreter's natives use.
        reflection::ReflectionContext& contextOf(services::ScriptInterpreter& interp)
        {
            return reflection::ReflectionContext::of(*interp.getEnvironment());
        }

        // MYT-540: each interpreter's Environment owns its own context, ids
        // carry that context's epoch, and one interpreter's reflection adds
        // nothing to another's context.
        void checkIdsDistinctAcrossInterpreters()
        {
            services::ScriptInterpreter alpha;
            alpha.parseAndRegisterClasses(kMyt538FooFirst);
            services::ScriptInterpreter beta;
            beta.parseAndRegisterClasses(kMyt538FooSecond);
            const int64_t alphaHandle = value::asInt(fooHandleOf(alpha));
            const size_t alphaLive = contextOf(alpha).liveHandleCount();
            const int64_t betaHandle = value::asInt(fooHandleOf(beta));

            require(&contextOf(alpha) != &contextOf(beta),
                    "MYT-540: each interpreter's Environment must own its own ReflectionContext");
            require(alphaHandle != betaHandle, "MYT-540: two interpreters must not issue the same reflection id");
            require(reflection::ReflectionId::epochOf(alphaHandle) == contextOf(alpha).currentEpoch() &&
                        reflection::ReflectionId::epochOf(betaHandle) == contextOf(beta).currentEpoch(),
                    "MYT-540: an id must carry the epoch of the context that issued it");
            require(contextOf(alpha).liveHandleCount() == alphaLive,
                    "MYT-540: the second interpreter's reflection must not add entries to the first one's context");
        }

        // MYT-543: whether two values are the same script object (the
        // canonical mirror), by pointer.
        bool sameObject(const value::Value& a, const value::Value& b)
        {
            return value::isAnyObject(a) && value::isAnyObject(b) &&
                   value::asObjectInstanceRaw(a) == value::asObjectInstanceRaw(b);
        }

        std::string classNameOf(ScriptAPI& api, const Class& cls)
        {
            value::Value nameValue = api.callMethod(cls.asValue(), "getName", {});
            if (value::isString(nameValue))
            {
                return value::asString(nameValue);
            }
            if (value::isInternedString(nameValue))
            {
                return value::asInternedString(nameValue).getString();
            }
            throw std::runtime_error("Class.getName() did not return a string");
        }

        void requireIntValue(const value::Value& value, int64_t expected, const std::string& label)
        {
            require(value::isInt(value), label + " must return an int");
            require(value::asInt(value) == expected,
                label + " expected " + std::to_string(expected) +
                ", got " + std::to_string(value::asInt(value)));
        }

        void requireFloatValue(const value::Value& value, double expected, const std::string& label)
        {
            require(value::isFloat(value), label + " must return a float");
            require(std::fabs(value::asFloat(value) - expected) < 0.000001,
                label + " returned unexpected float value");
        }

        void requireBoolValue(const value::Value& value, bool expected, const std::string& label)
        {
            require(value::isBool(value), label + " must return a bool");
            require(value::asBool(value) == expected, label + " returned unexpected bool value");
        }

        // MYT-645: a program is moved, never copied implicitly (a copy of one
        // a VM has run would carry inline caches into the original).
        static_assert(!std::is_copy_constructible_v<vm::bytecode::BytecodeProgram>,
                      "MYT-645: BytecodeProgram must not be copy-constructible");
        static_assert(!std::is_copy_assignable_v<vm::bytecode::BytecodeProgram>,
                      "MYT-645: BytecodeProgram must not be copy-assignable");
        static_assert(std::is_move_constructible_v<vm::bytecode::BytecodeProgram> &&
                      std::is_move_assignable_v<vm::bytecode::BytecodeProgram>,
                      "MYT-645: BytecodeProgram must stay movable");

        // Loads `program` into `interp` (inline caches on, the tier of the
        // running test) and reads every static through a method many times,
        // so the call and field sites take their cached forms.
        void runStaticReadersWarm(services::ScriptInterpreter& interp,
                                  vm::bytecode::BytecodeProgram program, bool jit)
        {
            interp.getVM()->setJitEnabled(jit);
            interp.getVM()->setICEnabled(true);
            interp.loadFromProgram(std::move(program), /*runStaticInitializers=*/true);
            for (int round = 0; round < 300; ++round)
            {
                requireIntValue(interp.callStaticMethod("Myt370Constants", "staticPointSumViaClassAccess", {}),
                                7, "staticPointSumViaClassAccess");
                requireIntValue(interp.callStaticMethod("Myt370Constants", "staticArrayMiddleViaClassAccess", {}),
                                13, "staticArrayMiddleViaClassAccess");
            }
        }
    }

    void ScriptApiNativeTestSuite::setupTests()
    {
        // ---- MYT-370: static final initializers before ScriptAPI calls ----

        // MYT-370 (rebuild regression): re-running a build must re-initialize
        // static finals. The original MYT-370 fix made them resolve on the first
        // build; this guards the editor's Stop -> Build Scripts -> Play cycle.
        // The teardown (resetForRebuild) clears the class registry and calls
        // VirtualMachine::reset(); reloading re-registers fresh FieldDefinitions
        // (static ints back at their 0 default) under a NEW BytecodeProgram and
        // re-runs the static initializers. Before the fix, reset() left
        // executedStaticInitializers populated, so the new program's identically
        // named "<static_init>$static" was treated as already-run and skipped,
        // leaving the fresh RIGHT at 0 — the VK-1311 symptom where
        // Input::isMouseButtonDown(Mouse::RIGHT) read button 0. Not JIT-specific:
        // the dedup lives in the bytecode VM lifecycle and reproduces with JIT
        // on or off.
        addInterpreterCallbackTest("MYT-370 static finals re-initialize after rebuild",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kStaticFinalInterop);
                requireIntValue(interp.getStaticField("Myt370Constants", "RIGHT"), 1, "RIGHT (first build)");

                // The rebuild loads a program compiled afresh, as a host does.
                // MYT-641: this used to load a copy of the program that had
                // just run, whose frame-name tables and inline caches pointed
                // into the original, freed by resetForRebuild. It went
                // unnoticed while the harness kept a second interpreter alive
                // through every test; without it this suite crashed in 2 runs
                // of 25 (--no-jit).
                vm::bytecode::BytecodeProgram rebuilt = compileAfresh(kStaticFinalInterop);
                interp.resetForRebuild();
                interp.loadFromProgram(std::move(rebuilt), /*runStaticInitializers=*/true);

                requireIntValue(interp.getStaticField("Myt370Constants", "LEFT"), 0, "LEFT (after rebuild)");
                requireIntValue(interp.getStaticField("Myt370Constants", "RIGHT"), 1, "RIGHT (after rebuild)");
                requireIntValue(interp.getStaticField("Myt370Constants", "MIDDLE"), 2, "MIDDLE (after rebuild)");
            });

        // MYT-641: a copy of a program has frame-name tables of its own.
        // They used to point into the program it was copied from.
        addInterpreterCallbackTest("MYT-641 a copied program owns its frame-name tables",
            "",
            [](services::ScriptInterpreter&) {
                const vm::bytecode::BytecodeProgram original = compileAfresh(kStaticFinalInterop);
                const vm::bytecode::BytecodeProgram copy = original.clone();
                size_t checked = 0;
                for (const auto& [name, metadata] : copy.getFunctions())
                {
                    const auto handle = copy.internFrameName(name);
                    require(handle == original.internFrameName(name),
                            "a copy should keep the frame-name handle of '" + name + "'");
                    require(copy.getFunctionMeta(handle) == &metadata,
                            "MYT-641: the copy's metadata of '" + name +
                            "' should be its own, not the copied program's");
                    ++checked;
                }
                require(checked > 0, "the fixture should define functions");
            });

        // MYT-645: once a VM has taken a program, its instructions and inline
        // caches belong to that VM. clone() refuses it instead of producing
        // a copy whose caches point into the original.
        addInterpreterCallbackTest("MYT-645 a program a VM has taken cannot be cloned",
            "",
            [](services::ScriptInterpreter& interp) {
                services::ScriptInterpreter host;
                runStaticReadersWarm(host, compileAfresh(kStaticFinalInterop), interp.getVM()->isJitEnabled());
                const vm::bytecode::BytecodeProgram* taken = host.getVM()->getProgram();
                require(taken != nullptr, "the interpreter should hold the program it loaded");
                bool refused = false;
                try
                {
                    vm::bytecode::BytecodeProgram copy = taken->clone();
                }
                catch (const std::logic_error&)
                {
                    refused = true;
                }
                require(refused, "MYT-645: clone() of a program a VM has run should throw std::logic_error");
            });

        // MYT-645: a clone made before the program runs is a program of its
        // own: it runs after the original and its interpreter are gone.
        addInterpreterCallbackTest("MYT-645 a clone made before running runs on its own",
            "",
            [](services::ScriptInterpreter& interp) {
                const bool jit = interp.getVM()->isJitEnabled();
                vm::bytecode::BytecodeProgram original = compileAfresh(kStaticFinalInterop);
                vm::bytecode::BytecodeProgram copy = original.clone();
                {
                    services::ScriptInterpreter first;
                    runStaticReadersWarm(first, std::move(original), jit);
                }
                services::ScriptInterpreter second;
                runStaticReadersWarm(second, std::move(copy), jit);
            });

        addCallbackTest("MYT-370 getStaticField returns initialized static finals",
            kStaticFinalInterop,
            [](ScriptAPI& api) {
                requireIntValue(api.getStaticField("Myt370Constants", "LEFT"), 0, "LEFT");
                requireIntValue(api.getStaticField("Myt370Constants", "RIGHT"), 1, "RIGHT");
                requireIntValue(api.getStaticField("Myt370Constants", "MIDDLE"), 2, "MIDDLE");
                requireFloatValue(api.getStaticField("Myt370Constants", "SCALE"), 1.5, "SCALE");
                requireBoolValue(api.getStaticField("Myt370Constants", "ENABLED"), true, "ENABLED");

                value::Value point = api.getStaticField("Myt370Constants", "POINT");
                require(value::isObject(point), "POINT must be an object");
                requireIntValue(api.callMethod(point, "sum", {}), 7, "POINT.sum()");

                value::Value values = api.getStaticField("Myt370Constants", "VALUES");
                require(value::isNativeArray(values), "VALUES must be a native array");
                const auto& array = value::asNativeArray(values);
                require(array->size() == 3, "VALUES length must be 3");
                requireIntValue(array->get(0), 8, "VALUES[0]");
                requireIntValue(array->get(1), 13, "VALUES[1]");
                requireIntValue(array->get(2), 21, "VALUES[2]");
            });

        addCallbackTest("MYT-370 Class::FIELD works in static methods after interop load",
            kStaticFinalInterop,
            [](ScriptAPI& api) {
                requireIntValue(api.callStaticMethod("Myt370Constants", "staticRightViaClassAccess", {}),
                    1, "staticRightViaClassAccess()");
                requireFloatValue(api.callStaticMethod("Myt370Constants", "staticScaleViaClassAccess", {}),
                    1.5, "staticScaleViaClassAccess()");
                requireBoolValue(api.callStaticMethod("Myt370Constants", "staticEnabledViaClassAccess", {}),
                    true, "staticEnabledViaClassAccess()");
                requireIntValue(api.callStaticMethod("Myt370Constants", "staticPointSumViaClassAccess", {}),
                    7, "staticPointSumViaClassAccess()");
                requireIntValue(api.callStaticMethod("Myt370Constants", "staticArrayMiddleViaClassAccess", {}),
                    13, "staticArrayMiddleViaClassAccess()");
            });

        addCallbackTest("MYT-370 Class::FIELD works in object methods after interop load",
            kStaticFinalInterop,
            [](ScriptAPI& api) {
                value::Value reader = api.createObject("Myt370Reader", {});
                requireIntValue(api.callMethod(reader, "readRight", {}), 1, "readRight()");
                requireFloatValue(api.callMethod(reader, "readScale", {}), 1.5, "readScale()");
                requireBoolValue(api.callMethod(reader, "readEnabled", {}), true, "readEnabled()");
                requireIntValue(api.callMethod(reader, "readPointSum", {}), 7, "readPointSum()");
                requireIntValue(api.callMethod(reader, "readArrayLast", {}), 21, "readArrayLast()");
            });

        // ---- getGenericArguments ----

        addCallbackTest("getGenericArguments returns [Int] for Box<Int>",
            kBootstrap,
            [](ScriptAPI& api) {
                value::Value box = api.callFunction("makeBox", {});
                auto args = api.getGenericArguments(box);
                require(args.size() == 1,
                    "expected 1 type argument, got " + std::to_string(args.size()));
                require(classNameOf(api, args[0]) == "Int",
                    "expected first type argument to be Int, got " +
                    classNameOf(api, args[0]));
            });

        addCallbackTest("getGenericArguments returns empty for non-generic",
            kBootstrap,
            [](ScriptAPI& api) {
                value::Value animal = api.callFunction("makeAnimal", {});
                auto args = api.getGenericArguments(animal);
                require(args.empty(),
                    "expected empty type arguments, got " + std::to_string(args.size()));
            });

        // ---- isInstanceOf (string + Class overloads) ----

        addCallbackTest("isInstanceOf(box, \"Box<Int>\") == true",
            kBootstrap,
            [](ScriptAPI& api) {
                value::Value box = api.callFunction("makeBox", {});
                require(api.isInstanceOf(box, "Box<Int>"),
                    "box should be instanceof Box<Int>");
            });

        addCallbackTest("isInstanceOf(box, classOf(\"Box<Int>\")) matches string overload",
            kBootstrap,
            [](ScriptAPI& api) {
                value::Value box = api.callFunction("makeBox", {});
                Class cls = api.classOf("Box<Int>");
                require(api.isInstanceOf(box, cls),
                    "Class-overload should agree with string overload");
                require(api.isInstanceOf(box, "Box<Int>") == api.isInstanceOf(box, cls),
                    "string and Class overloads must return identical results");
            });

        // ---- getClass cross-surface identity ----

        addCallbackTest("getClass(box) identity matches Class.forName(\"Box<Int>\")",
            kBootstrap,
            [](ScriptAPI& api) {
                value::Value box = api.callFunction("makeBox", {});
                Class viaGetClass = api.getClass(box);
                Class viaClassOf = api.classOf("Box<Int>");
                require(sameObject(viaGetClass.asValue(), viaClassOf.asValue()),
                    "MYT-543: getClass(box) and classOf(\"Box<Int>\") must return the same Class object");
            });

        addCallbackTest("classOf identity equals script forName",
            kBootstrap,
            [](ScriptAPI& api) {
                // MYT-543: language-side Class::forName("Box<Int>") and the
                // native classOf return the one canonical Class.
                value::Value langClass = api.callFunction("langForNameClass", {});
                Class nativeCls = api.classOf("Box<Int>");
                require(sameObject(langClass, nativeCls.asValue()),
                    "native classOf and language forName must return the same Class object");
            });

        // ---- Error paths ----

        addCallbackTest("classOf(\"NonExistentType\") throws cleanly",
            kBootstrap,
            [](ScriptAPI& api) {
                bool threw = false;
                try {
                    api.classOf("NonExistentTypeXYZ");
                } catch (const std::exception&) {
                    threw = true;
                }
                require(threw, "classOf on unknown type must throw");
            });

        // MYT-547: getClass answers every value, as language-side getClass()
        // does: a raw int gives the Int class (it used to throw).
        addCallbackTest("getClass on an int value gives the Int class",
            kBootstrap,
            [](ScriptAPI& api) {
                const Class viaInt = api.getClass(value::Value(int64_t{1}));
                require(sameObject(viaInt.asValue(), api.classOf("Int").asValue()),
                    "MYT-547: getClass(1) must return the same Class object as classOf(\"Int\")");
                bool threw = false;
                try {
                    api.getClass(value::Value(nullptr));
                } catch (const errors::ObjectException&) {
                    threw = true;
                }
                require(threw, "getClass on null must throw ObjectException");
            });

        addCallbackTest("getGenericArguments on non-object throws cleanly",
            kBootstrap,
            [](ScriptAPI& api) {
                value::Value notAnObject(std::string("hello"));
                bool threw = false;
                try {
                    api.getGenericArguments(notAnObject);
                } catch (const errors::ObjectException&) {
                    threw = true;
                }
                require(threw, "getGenericArguments on string must throw ObjectException");
            });

        // ---- Smoke: returned Class is callable through ScriptAPI ----

        addCallbackTest("returned Class is callable via ScriptAPI::callMethod",
            kBootstrap,
            [](ScriptAPI& api) {
                value::Value box = api.callFunction("makeBox", {});
                auto args = api.getGenericArguments(box);
                require(args.size() == 1, "expected 1 type argument");

                // args[0].callMethod("getName") should work — proves the
                // returned Class is a live ObjectInstance, not a stub.
                value::Value name = api.callMethod(args[0].asValue(), "getName", {});
                std::string nameStr;
                if (value::isString(name)) {
                    nameStr = value::asString(name);
                } else if (value::isInternedString(name)) {
                    nameStr = value::asInternedString(name).getString();
                } else {
                    throw std::runtime_error("getName did not return a string");
                }
                require(nameStr == "Int",
                    "args[0].getName() should be Int, got " + nameStr);
            });

        // === MYT-612: embedding API and runtime equality ===

        // A script's functions stay callable after runScript returns. The
        // compiled program was a stack local of the execution strategy, so
        // callFunction after runScript read freed memory.
        addInterpreterCallbackTest("MYT-612 callFunction after runScript",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.runScript(kMyt612Functions);
                requireIntValue(interp.callFunction("twice", {value::Value(int64_t{21})}), 42, "twice(21)");
                requireIntValue(interp.callFunction("twice", {value::Value(int64_t{4})}), 8, "twice(4)");
            });

        // `==` no longer equates a bool with the int 0 or 1, so `!=` is its
        // negation (both answered true for `true` and `1`). The 300 calls
        // reach the JIT's helpers, which share the interpreter's rule.
        addCallbackTest("MYT-612 bool and int compare unequal in both tiers",
            kMyt612Functions,
            [](ScriptAPI& api) {
                const value::Value yes(true);
                const value::Value one(int64_t{1});
                for (int i = 0; i < 300; ++i)
                {
                    requireBoolValue(api.callFunction("same", {yes, one}), false, "same(true, 1)");
                    requireBoolValue(api.callFunction("differ", {yes, one}), true, "differ(true, 1)");
                    requireBoolValue(api.callFunction("same", {one, yes}), false, "same(1, true)");
                    requireBoolValue(api.callFunction("same", {one, one}), true, "same(1, 1)");
                }
            });

        // === MYT-538: reflection state across a rebuild and between interpreters ===
        // Class.forName after a rebuild reflects on the rebuilt class.
        addInterpreterCallbackTest("MYT-538 forName after resetForRebuild returns the rebuilt class",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kMyt538FooFirst);
                require(stringOf(interp.callFunction("fooFieldName")) == "firstBuild",
                        "the first build's Foo has the field firstBuild");

                vm::bytecode::BytecodeProgram rebuilt = compileAfresh(kMyt538FooSecond);
                interp.resetForRebuild();
                interp.loadFromProgram(std::move(rebuilt), /*runStaticInitializers=*/true);

                require(stringOf(interp.callFunction("fooFieldName")) == "secondBuild",
                        "MYT-538: forName after resetForRebuild must reflect on the rebuilt Foo");
            });

        // A raw handle the host kept across the rebuild names a class that
        // is gone: it must fail, never reflect on the rebuilt Foo.
        addInterpreterCallbackTest("MYT-538 a handle kept across resetForRebuild does not resolve to the rebuilt class",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kMyt538FooFirst);
                const value::Value stale = fooHandleOf(interp);

                vm::bytecode::BytecodeProgram rebuilt = compileAfresh(kMyt538FooSecond);
                interp.resetForRebuild();
                interp.loadFromProgram(std::move(rebuilt), /*runStaticInitializers=*/true);

                const value::Value fresh = fooHandleOf(interp);
                require(value::asInt(fresh) != value::asInt(stale),
                        "the rebuilt Foo should get a handle of its own");
                std::string resolved;
                const std::string error = errorOf([&] {
                    resolved = stringOf(interp.callFunction("firstFieldOfHandle", {stale}));
                });
                require(!error.empty(),
                        "MYT-538: a handle from before the rebuild resolved (to field '" + resolved + "')");
                require(error.find("Stale reflection handle: issued before the environment was rebuilt") !=
                            std::string::npos,
                        "MYT-540: a handle from before the rebuild should be rejected as stale, got: " + error);
            });

        // A MYT-538 canary until MYT-540 gave each Environment its own
        // reflection context: with one process-wide registry the second
        // interpreter resolved the first one's handle to that one's Foo.
        addCallbackTest("MYT-538 an interpreter's reflection handle does not resolve in another interpreter",
            "",
            [](ScriptAPI&) { checkForeignHandleRejected(); });

        // === MYT-547: getClass without lib/reflect names the missing import ===
        // myt549TargetFirst.mt imports nothing: the FFI getClass reaches the
        // mirror factory, which reports what to import (catchable in a script
        // that loaded lib/exceptions, a plain error here).
        addCallbackTest("MYT-547 getClass without lib/reflect names the import",
            kMyt549First,
            [](ScriptAPI& api) {
                const value::Value target = api.createObject("Target");
                const std::string error = errorOf([&] { api.getClass(target); });
                require(error.find("import lib/reflect/Class.mt") != std::string::npos,
                        "MYT-547: getClass without lib/reflect should name the import, got: " + error);
            });

        // === MYT-549: a resolved call target is valid for one program set ===
        // A host keeps a resolved target (MYT-408's method handles): it runs
        // without a name lookup while the VM's programs are unchanged, and is
        // rejected once they change. The name-based entries re-resolve.
        addInterpreterCallbackTest("MYT-549 a resolved target kept across resetForRebuild is rejected",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kMyt549First);
                auto vm = interp.getVM();
                const value::Value target = interp.createObject("Target");
                const auto* instance = value::asObjectInstanceRaw(target);
                require(instance != nullptr, "Target should construct");
                const auto resolved = vm->resolveInstanceTarget(*instance->getClassDefinition(), "answer", 0);
                require(vm->isCurrent(resolved), "a freshly resolved target is current");
                require(stringOf(vm->invokeResolved(resolved, target, {})) == "first build",
                        "invokeResolved runs the resolved body");

                // Any change of the program set makes it stale, even re-setting the same program.
                vm->setProgram(vm->getProgram());
                require(!vm->isCurrent(resolved), "setProgram must invalidate resolved targets");
                const auto again = vm->resolveInstanceTarget(*instance->getClassDefinition(), "answer", 0);
                require(again.function == resolved.function, "re-resolving finds the same body");

                vm::bytecode::BytecodeProgram rebuilt = compileAfresh(kMyt549Second);
                interp.resetForRebuild();
                interp.loadFromProgram(std::move(rebuilt), /*runStaticInitializers=*/true);
                auto rebuiltVm = interp.getVM();
                require(!rebuiltVm->isCurrent(again), "a target from before the rebuild must not be current");
                const std::string error = errorOf([&] { rebuiltVm->invokeResolved(again, target, {}); });
                require(error.find("Stale call target 'Target::answer'") != std::string::npos,
                        "MYT-549: a target from before the rebuild should be rejected as stale, got: " + error);

                const value::Value fresh = interp.createObject("Target");
                require(stringOf(interp.callMethod(fresh, "answer", {})) == "second build",
                        "callMethod resolves the rebuilt body");
            });

        // === MYT-540: per-Environment reflection context ===
        addCallbackTest("MYT-540 each interpreter has its own reflection context and ids",
            "",
            [](ScriptAPI&) { checkIdsDistinctAcrossInterpreters(); });

        // EnvironmentBuilder and ScriptInterpreter both call registerAll.
        addInterpreterCallbackTest("MYT-540 registerAll is idempotent per Environment",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kMyt538FooFirst);
                const int64_t before = value::asInt(fooHandleOf(interp));
                auto env = interp.getEnvironment();
                reflection::ReflectionContext* context = &reflection::ReflectionContext::of(*env);
                const size_t live = context->liveHandleCount();

                reflection::ReflectionNatives::registerAll(env);

                require(&reflection::ReflectionContext::of(*env) == context,
                        "MYT-540: a second registerAll must keep the installed context");
                require(env->getNativeRegistry()->findNativeFunction("__reflect_forNameMirror").userData == context,
                        "MYT-540: every reflection native gets the Environment's context as userData");
                require(context->liveHandleCount() == live,
                        "MYT-540: a second registerAll must keep the context's entries");
                require(value::asInt(fooHandleOf(interp)) == before,
                        "MYT-540: Foo must keep its id across a second registerAll");
            });

        addInterpreterCallbackTest("MYT-540 resetForRebuild moves reflection to a new epoch and drops every entry",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kMyt538FooFirst);
                const int64_t handle = value::asInt(fooHandleOf(interp));
                reflection::ReflectionContext& context = contextOf(interp);
                const uint32_t epoch = context.currentEpoch();
                require(reflection::ReflectionId::epochOf(handle) == epoch, "an id carries its context's epoch");
                require(context.liveHandleCount() > 0, "forName should have registered Foo");

                vm::bytecode::BytecodeProgram rebuilt = compileAfresh(kMyt538FooSecond);
                interp.resetForRebuild();

                require(&contextOf(interp) == &context,
                        "MYT-540: the context is reset in place, never replaced (natives keep it as userData)");
                require(context.liveHandleCount() == 0, "MYT-540: resetForRebuild must drop every reflection entry");
                require(context.currentEpoch() != epoch, "MYT-540: resetForRebuild must move to a new epoch");

                interp.loadFromProgram(std::move(rebuilt), /*runStaticInitializers=*/true);
                const int64_t fresh = value::asInt(fooHandleOf(interp));
                require(reflection::ReflectionId::epochOf(fresh) == context.currentEpoch(),
                        "MYT-540: ids issued after the rebuild carry the new epoch");
            });

        // A host that keeps an api::Class across a rebuild gets the stale
        // error instead of a silently different class.
        addInterpreterCallbackTest("MYT-540 a host's Class kept across resetForRebuild is rejected as stale",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kMyt538FooFirst);
                const Class kept(interp.callFunction("fooClass"));

                vm::bytecode::BytecodeProgram rebuilt = compileAfresh(kMyt538FooSecond);
                interp.resetForRebuild();
                interp.loadFromProgram(std::move(rebuilt), /*runStaticInitializers=*/true);

                ScriptAPI api(interp.getEnvironment(), interp.getVM().get());
                const value::Value foo = interp.callFunction("newFoo");
                const std::string error = errorOf([&] { (void)api.isInstanceOf(foo, kept); });
                require(error.find("Stale reflection handle: issued before the environment was rebuilt") !=
                            std::string::npos,
                        "MYT-540: a Class kept across the rebuild should be rejected as stale, got: " + error);
            });

        // === MYT-543: canonical mirrors follow the reflection context's lifecycle ===
        addInterpreterCallbackTest("MYT-543 resetForRebuild replaces the canonical Class",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kMyt538FooFirst);
                const value::Value first = interp.callFunction("fooClass");
                require(sameObject(first, interp.callFunction("fooClass")),
                        "MYT-543: forName must return the canonical Class every time");

                vm::bytecode::BytecodeProgram rebuilt = compileAfresh(kMyt538FooSecond);
                interp.resetForRebuild();
                interp.loadFromProgram(std::move(rebuilt), /*runStaticInitializers=*/true);

                const value::Value second = interp.callFunction("fooClass");
                require(!sameObject(first, second), "MYT-543: the rebuilt Foo must get a new Class mirror");
                require(sameObject(second, interp.callFunction("fooClass")),
                        "MYT-543: the rebuilt Foo's Class must be canonical too");
            });

        // === MYT-544: an interface mirror does not outlive its interface ===
        addInterpreterCallbackTest("MYT-544 removing an interface drops its mirrors",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kMyt544Interface);
                const int64_t handle = value::asInt(mirrorIdOf(interp.callFunction("drawableClass")));
                reflection::ReflectionContext& context = contextOf(interp);
                const size_t live = context.liveHandleCount();
                auto env = interp.getEnvironment();
                require(env->removeInterface("Drawable"), "Drawable should be registered");
                // The interface's handle and its method mirror go.
                require(context.liveHandleCount() + 2 <= live,
                        "MYT-544: removing Drawable must drop its Class and Method mirrors");
                const std::string error = errorOf([&] { (void)context.mirrorOf(env, handle); });
                require(error.find("Stale reflection handle: its class was unloaded") != std::string::npos,
                        "MYT-544: a removed interface's handle must be stale, got: " + error);
            });

        addInterpreterCallbackTest("MYT-544 cleanupUnusedInterfaces drops the mirrors of what it removes",
            "",
            [](services::ScriptInterpreter& interp) {
                interp.parseAndRegisterClasses(kMyt544Interface);
                const int64_t handle = value::asInt(mirrorIdOf(interp.callFunction("goneClass")));
                reflection::ReflectionContext& context = contextOf(interp);
                auto env = interp.getEnvironment();
                // The mirror holds the interface weakly: it does not keep it registered.
                require(env->cleanupUnusedInterfaces() > 0, "Gone is used by nothing and should be removed");
                require(!env->findInterface("Gone"), "Gone should be gone");
                const std::string error = errorOf([&] { (void)context.mirrorOf(env, handle); });
                require(error.find("Stale reflection handle") != std::string::npos,
                        "MYT-544: a cleaned-up interface's handle must be stale, got: " + error);
            });

        // ---- MYT-552: host calls are not reflection: no InvocationTargetException ----
        addCallbackTest("MYT-552 host calls get the script's own exception",
            kMyt552HostCalls,
            [](ScriptAPI& api) {
                value::Value thrower = api.createObject("Myt552Thrower", {});
                requireOwnException([&] { api.callMethod(thrower, "run", {}); }, "callMethod");
                requireOwnException([&] { api.callStaticMethod("Myt552Thrower", "runStatic", {}); },
                                    "callStaticMethod");
                requireOwnException([&] { api.createObject("Myt552Thrower", {value::Value(int64_t{1})}); },
                                    "createObject");
            });

        setupNativeStackTests();
        setupNestedUnwindTests();
        setupAsyncLambdaTests();
        setupRebuildTests();
        setupCallNameTests();
        setupBlockOnTests();
    }
}

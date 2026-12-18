#include "ReflectionTestSuite.hpp"
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>
#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/UserException.hpp"
#include "../../reflection/core/InvocationTargetWrapper.hpp"
#include "../../reflection/core/ReflectionContext.hpp"
#include "../../reflection/core/TypeMirrorFactory.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"

// MYT-555: the reflection ABI stamp, and the fallbacks of a program that does
// not import lib/reflect. Since MYT-555 removed the raw int-handle natives a
// script cannot reach those fallbacks any more; the host calls the natives
// that take raw ids (the ones lib/reflect calls with a mirror's own id).
namespace tests::testSuite
{
    using namespace testFramework;

    namespace
    {
        const std::string kHost = "mType/tests/testFiles/reflection/host/";

        void check(bool ok, const std::string& message)
        {
            if (!ok) throw std::runtime_error(message);
        }

        bool contains(const std::string& text, const std::string& part)
        {
            return text.find(part) != std::string::npos;
        }

        // The registered native `name`, called the way the VM calls it.
        value::Value callNative(services::ScriptInterpreter& interp, const std::string& name,
                                std::vector<value::Value> args)
        {
            auto env = interp.getEnvironment();
            const auto fn = env->getNativeRegistry()->findNativeFunction(name);
            check(static_cast<bool>(fn), name + " is not registered");
            environment::NativeContext ctx{ env, interp.getVM() };
            return fn(ctx, std::span<const value::Value>(args.data(), args.size()));
        }

        // The raw reflection id of a class, as Class::forName resolves it.
        int64_t classIdOf(services::ScriptInterpreter& interp, const std::string& className)
        {
            auto env = interp.getEnvironment();
            return reflection::TypeMirrorFactory::forName(reflection::ReflectionContext::of(*env), env, className);
        }

        // A missing-field lookup on Holder, through the id-taking native.
        void lookUpMissingField(services::ScriptInterpreter& interp)
        {
            const int64_t holder = classIdOf(interp, "Holder");
            callNative(interp, "__reflect_getFieldMirror", { value::Value(holder), value::Value(std::string("nope")),
                                                           value::Value(false) });
            throw std::runtime_error("the lookup of a missing field returned");
        }

        // MYT-541: NoSuchFieldException and ReflectiveOperationException are not
        // loaded; the failure arrives as RuntimeException, the intended class
        // name in front of the message.
        void checkFallbackToRuntimeException(services::ScriptInterpreter& interp)
        {
            interp.parseAndRegisterClasses(kHost + "fallbackRuntimeOnly.mt");
            try
            {
                lookUpMissingField(interp);
            }
            catch (const errors::UserException& e)
            {
                check(e.getExceptionTypeName() == "RuntimeException",
                      "MYT-541: expected the nearest loaded ancestor RuntimeException, got " +
                          e.getExceptionTypeName());
                check(e.getDetail() == "NoSuchFieldException: Field not found: nope",
                      "MYT-541: the message should name the intended class, got: " + e.getDetail());
            }
        }

        // MYT-541: no exception class is loaded; the failure is a plain runtime
        // error whose message still names the intended class.
        void checkFallbackWithoutExceptionLibrary(services::ScriptInterpreter& interp)
        {
            interp.parseAndRegisterClasses(kHost + "fallbackNoExceptions.mt");
            try
            {
                lookUpMissingField(interp);
            }
            catch (const errors::UserException& e)
            {
                throw std::runtime_error("MYT-541: expected a plain runtime error, got a script exception " +
                                         e.getExceptionTypeName());
            }
            catch (const errors::RuntimeException& e)
            {
                check(contains(e.what(), "NoSuchFieldException: Field not found: nope"),
                      std::string("MYT-541: the message should name the intended class, got: ") + e.what());
            }
        }

        // MYT-552: InvocationTargetException is not loaded; the target's own
        // exception leaves the wrapper as it was thrown.
        void checkTargetExceptionUnwrappedWithoutLibrary(services::ScriptInterpreter& interp)
        {
            interp.parseAndRegisterClasses(kHost + "fallbackRuntimeOnly.mt");
            const value::Value worker = interp.createObject("Worker");
            try
            {
                reflection::InvocationTargetWrapper::call(interp.getEnvironment(), [&] {
                    return interp.callMethod(worker, "run", {});
                });
                throw std::runtime_error("Worker.run returned");
            }
            catch (const errors::UserException& e)
            {
                check(e.getExceptionTypeName() == "IllegalStateException",
                      "MYT-552: without InvocationTargetException the original should propagate, got " +
                          e.getExceptionTypeName());
                check(e.getDetail() == "raw", "MYT-552: the original's message, got: " + e.getDetail());
            }
        }

        // MYT-555: an engine whose reflection ABI is not lib/reflect's stops
        // the program in Class's static initializer, before its main code.
        void checkAbiMismatchStopsBeforeMain(services::ScriptInterpreter& interp)
        {
            static bool mainRan = false;
            mainRan = false;
            interp.registerNativeFunction("__abiTestMainRan", { nullptr,
                [](void*, environment::NativeContext&, std::span<const value::Value>) -> value::Value {
                    mainRan = true;
                    return std::monostate{};
                } });
            interp.registerNativeFunction("__reflect_abiVersion", { nullptr,
                [](void*, environment::NativeContext&, std::span<const value::Value>) -> value::Value {
                    return int64_t{999};
                } });
            std::string error;
            try
            {
                interp.runScript(kHost + "abiStamp.mt");
            }
            catch (const std::exception& e)
            {
                error = e.what();
            }
            check(contains(error, "lib/reflect expects reflection ABI 1, engine provides 999"),
                  "MYT-555: the mismatch should name both ABIs, got: " + (error.empty() ? "no error" : error));
            check(!mainRan, "MYT-555: the program's main code ran despite the ABI mismatch");
        }
    }

    void ReflectionTestSuite::setupMyt555Tests()
    {
        // === MYT-555: the reflection ABI stamp ===
        addOutputVerificationTest("MYT-555 Reflection ABI Stamp", passPath + "reflectAbiStamp.mt");
        addInterpreterCallbackTest("MYT-555 Reflection ABI Mismatch Stops Before Main", "",
                                   checkAbiMismatchStopsBeforeMain);

        // === MYT-541 / MYT-552: without lib/reflect (host-driven since MYT-555) ===
        addInterpreterCallbackTest("MYT-541 Catch Reflect Fallback Runtime", "", checkFallbackToRuntimeException);
        addInterpreterCallbackTest("MYT-541 Fallback Without Exception Library", "",
                                   checkFallbackWithoutExceptionLibrary);
        addInterpreterCallbackTest("MYT-552 Without lib/reflect The Original Propagates", "",
                                   checkTargetExceptionUnwrappedWithoutLibrary);
    }
}

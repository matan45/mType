#include "VirtualMachine.hpp"
#include <cstddef>
#include <exception>
#include <optional>
#include "utils/InteropCallShell.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/ClassNotFoundException.hpp"
#include "../../errors/NullPointerException.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/NativeStoreCall.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/SignatureUtils.hpp"

// The name-based interop entry points: reflection (Method.invoke),
// ScriptAPI::callMethod / callStaticMethod, the plugin ABI and the net
// natives. MYT-549: each resolves its target once, in every loaded program,
// and runs it through the shared frame runner (VirtualMachineInteropResolved).
namespace vm::runtime
{
    namespace
    {
        // MYT-570: a store-backed HashMap / HashSet answers its intercepted
        // methods from the native store, as every CALL_METHOD path does.
        // Reflection Method.invoke, ScriptAPI::callMethod and plugins reach
        // invokeMethod instead, and used to run the .mt body against the
        // store's empty fields (size() returned 0).
        bool tryNativeStoreCall(runtimeTypes::klass::ObjectInstance& instance,
                                const std::string& methodName,
                                std::span<const value::Value> args,
                                environment::Environment* env,
                                value::Value& out)
        {
            if (!instance.getSpecializedCollection())
            {
                return false;
            }
            return value::NativeStoreCall::tryInvoke(
                instance, runtimeTypes::klass::SignatureUtils::extractSimpleName(methodName), args, env, out);
        }
    }

    value::Value VirtualMachine::invokeMethod(std::shared_ptr<runtimeTypes::klass::ObjectInstance> instance,
                                              const std::string& methodName,
                                              std::span<const value::Value> args)
    {
        return utils::runInteropCall(*this, [&](const NestedEntry& entry, std::optional<std::exception_ptr>& escaped)
        {
            if (!program)
            {
                throw errors::RuntimeException(
                    "No program loaded - cannot invoke method in bytecode mode without compiled bytecode");
            }
            requireNativeStackForInterop();  // MYT-642

            if (!instance)
            {
                throw errors::NullPointerException("Cannot call method '" + methodName + "' on null object");
            }

            value::Value storeResult;
            if (tryNativeStoreCall(*instance, methodName, args, environment.get(), storeResult))
            {
                return storeResult;
            }

            const auto target = resolveInstanceTarget(*instance->getClassDefinition(), methodName, args.size());
            const value::Value receiver(instance);
            return runResolvedMethod(entry, target, &receiver, args, escaped);
        });
    }

    value::Value VirtualMachine::invokeStaticMethod(const std::string& className,
                                                    const std::string& methodName,
                                                    std::span<const value::Value> args)
    {
        return utils::runInteropCall(*this, [&](const NestedEntry& entry, std::optional<std::exception_ptr>& escaped)
        {
            if (!program)
            {
                throw errors::RuntimeException(
                    "No program loaded - cannot invoke static method in bytecode mode without compiled bytecode");
            }
            requireNativeStackForInterop();  // MYT-642

            auto classDef = environment->findClass(className);
            if (!classDef)
            {
                throw errors::ClassNotFoundException(className);
            }

            const auto target = resolveStaticTarget(*classDef, methodName, args.size());
            return runResolvedMethod(entry, target, nullptr, args, escaped);
        });
    }
}

#include "ReflectForwarderIntrinsic.hpp"
#include "GetClassIntrinsic.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/NativeRegistry.hpp"

namespace vm::compiler::types
{
    const constants::stdlib::reflect::NativeForwarder* ReflectForwarderIntrinsic::match(
        const environment::Environment& env, const std::string& receiverClassName, const std::string& methodName,
        const std::string& callName, std::size_t argCount, bool hasTypeArguments)
    {
        if (hasTypeArguments)
        {
            return nullptr;
        }
        for (const auto& forwarder : constants::stdlib::reflect::FORWARDERS)
        {
            if (receiverClassName != forwarder.className || methodName != forwarder.method ||
                argCount != forwarder.arity)
            {
                continue;
            }
            // lib/reflect's class, not a user class of the same name.
            if (!GetClassIntrinsic::reflectionLibraryLoaded(env))
            {
                return nullptr;
            }
            auto classDef = env.findClass(forwarder.className);
            if (!classDef || !classDef->hasField(constants::stdlib::reflect::NATIVE_HANDLE))
            {
                return nullptr;
            }
            // The wrapper itself, declared by the class and final: no
            // subclass can override what the native would skip.
            const auto declared = classDef->findInstanceMethodForCallNameCached(callName, argCount, env);
            if (!declared.method || declared.definingClassName != forwarder.className ||
                !declared.method->isFinal() || !declared.method->getGenericTypeParameters().empty())
            {
                return nullptr;
            }
            auto natives = env.getNativeRegistry();
            if (!natives || !natives->hasNativeFunction(forwarder.native))
            {
                return nullptr;
            }
            return &forwarder;
        }
        return nullptr;
    }
}

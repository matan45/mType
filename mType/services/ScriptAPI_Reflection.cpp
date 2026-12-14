#include "ScriptAPI.hpp"
#include <cstdint>
#include "../environment/registry/ClassDefinition.hpp"
#include "../value/ObjectInstance.hpp"
#include "../value/ValueShim.hpp"
#include "../value/NativeArray.hpp"
#include "../errors/ObjectException.hpp"
#include "../errors/RuntimeException.hpp"
#include "../vm/runtime/executors/TypeExecutor.hpp"
#include "../reflection/core/Assignability.hpp"
#include "../reflection/core/ReflectionContext.hpp"
#include "../reflection/core/TypeMirrorFactory.hpp"
#include "../types/UnifiedType.hpp"

namespace services
{
    namespace
    {
        std::shared_ptr<runtimeTypes::klass::ObjectInstance>
        asObjectInstance(const value::Value& v, const char* apiName)
        {
            if (value::isStackObject(v))
            {
                auto* raw = value::asObjectInstanceRaw(v);
                if (!raw)
                {
                    throw errors::ObjectException(
                        "Value is a null object", "", apiName);
                }
                return std::shared_ptr<runtimeTypes::klass::ObjectInstance>(
                    raw, [](runtimeTypes::klass::ObjectInstance*) {});
            }
            if (!value::isObject(v))
            {
                throw errors::ObjectException(
                    "Value is not an object", "", apiName);
            }
            auto instance = value::asObject(v);
            if (!instance)
            {
                throw errors::ObjectException(
                    "Value is a null object", "", apiName);
            }
            return instance;
        }
    }

    // MYT-543: getClass, classOf and getGenericArguments return the canonical
    // Class mirror straight from the reflection core: the same object
    // language-side Class::forName returns, with no script call.
    api::Class ScriptAPI::getClass(const value::Value& object)
    {
        auto instance = asObjectInstance(object, "ScriptAPI::getClass");

        // The canonical parameterized name the bytecode INSTANCEOF op builds
        // (e.g. "Box<Int>" with ", " spacing), resolved like Class::forName.
        std::string canonicalName =
            vm::runtime::TypeExecutor::reconstructObjectFullType(instance.get());
        if (canonicalName.empty())
        {
            canonicalName = instance->getClassDefinition()->getName();
        }
        return classOf(canonicalName);
    }

    api::Class ScriptAPI::classOf(const std::string& typeName)
    {
        auto& context = reflection::ReflectionContext::of(*environment);
        const int64_t handle = reflection::TypeMirrorFactory::forName(context, environment, typeName);
        return api::Class(context.mirrorOf(environment, handle));
    }

    std::vector<api::Class> ScriptAPI::getGenericArguments(const value::Value& object)
    {
        auto& context = reflection::ReflectionContext::of(*environment);
        const api::Class cls = getClass(object);
        const int64_t handle = context.resolveMirror(environment, cls.asValue(), reflection::HandleType::CLASS).handle;

        std::vector<api::Class> result;
        auto reified = context.getReifiedType(handle);
        if (!reified)
        {
            return result;  // an open or non-generic class has no type arguments
        }
        for (const auto& argument : reified->getTypeArguments())
        {
            if (!argument)
            {
                throw errors::RuntimeException("Invalid null type argument in reified type");
            }
            // A nested closed form (List<Int> in Map<String, List<Int>>) gets
            // its own closed handle, as Class.getTypeArguments() does.
            const int64_t argumentHandle = reflection::TypeMirrorFactory::handleFor(context, argument, environment);
            result.emplace_back(context.mirrorOf(environment, argumentHandle));
        }
        return result;
    }

    bool ScriptAPI::isInstanceOf(const value::Value& object,
                                 const std::string& fullyParameterizedType)
    {
        // Shared code path with bytecode INSTANCEOF — same routine in
        // TypeExecutor handles primitives, parameterized objects, and the
        // interface hierarchy walk.
        return vm::runtime::TypeExecutor::checkInstanceOfByName(
            object, fullyParameterizedType, environment);
    }

    bool ScriptAPI::isInstanceOf(const value::Value& object, const api::Class& cls)
    {
        // MYT-543: only the canonical Class mirror is accepted; a mirror kept
        // across a rebuild (or from another interpreter) fails with the
        // context's stale-handle error (MYT-540).
        auto& context = reflection::ReflectionContext::of(*environment);
        const int64_t handle = context.resolveMirror(environment, cls.asValue(), reflection::HandleType::CLASS).handle;
        // MYT-544: Class.isInstance's rule (a type parameter tests its bounds).
        return reflection::Assignability::isInstance(context, handle, object, environment);
    }
}

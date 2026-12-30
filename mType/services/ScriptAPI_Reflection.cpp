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
#include "../reflection/core/ClassMirrors.hpp"
#include "../reflection/core/ProgramCatalog.hpp"
#include "../reflection/core/ReflectionContext.hpp"
#include "../reflection/core/TypeMirrorFactory.hpp"
#include "../types/UnifiedType.hpp"

namespace services
{
    // MYT-543: getClass, classOf and getGenericArguments return the canonical
    // Class mirror straight from the reflection core: the same object
    // language-side Class::forName returns, with no script call.
    // MYT-547: getClass answers every value as language-side getClass() does
    // (objects, value objects, primitives as their box class, arrays,
    // lambdas): one code path (MYT-42).
    api::Class ScriptAPI::getClass(const value::Value& object)
    {
        if (value::isNullType(object) || value::isVoid(object))
        {
            throw errors::ObjectException("Value is a null object", "", "ScriptAPI::getClass");
        }
        return api::Class(reflection::ClassMirrors::mirrorOfValue(environment, object));
    }

    api::Class ScriptAPI::classOf(const std::string& typeName)
    {
        auto& context = reflection::ReflectionContext::of(*environment);
        const int64_t handle = reflection::TypeMirrorFactory::forName(context, environment, typeName);
        return api::Class(context.mirrorOf(environment, handle));
    }

    std::vector<api::Class> ScriptAPI::getGenericArguments(const value::Value& object)
    {
        if (!value::isAnyObject(object) || value::asObjectInstanceRaw(object) == nullptr)
        {
            throw errors::ObjectException("Value is not an object", "", "ScriptAPI::getGenericArguments");
        }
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

    std::vector<api::Class> ScriptAPI::findClassesWithAnnotation(const std::string& annotationName)
    {
        auto& context = reflection::ReflectionContext::of(*environment);
        std::vector<api::Class> result;
        for (const auto& classDef :
             reflection::ProgramCatalog::classesWithAnnotation(environment, std::nullopt, annotationName))
        {
            result.emplace_back(context.mirrorOf(environment, context.getOrCreateClassHandle(classDef)));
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

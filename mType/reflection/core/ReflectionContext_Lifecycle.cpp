#include "ReflectionContext.hpp"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <string>
#include <typeinfo>
#include <unordered_set>
#include <utility>
#include <vector>
#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../errors/RuntimeException.hpp"

namespace reflection
{
    namespace
    {
        // MYT-540: the one process-wide reflection value. It hands every
        // context a fresh epoch when it is created and at each reset, so an id
        // is unique across all interpreters and rebuilds of the process and an
        // id from another interpreter is told apart from a stale one. It holds
        // no reflection objects.
        std::atomic<uint32_t> nextEpoch{1};

        uint32_t takeEpoch()
        {
            const uint32_t taken = nextEpoch.fetch_add(1, std::memory_order_relaxed);
            if (taken == 0 || taken > ReflectionId::MAX_EPOCH)
            {
                throw errors::RuntimeException("Reflection epochs exhausted");
            }
            return taken;
        }

        bool epochWasIssued(uint32_t epoch)
        {
            return epoch != 0 && epoch < nextEpoch.load(std::memory_order_relaxed);
        }

        // The Environment service key of the reflection context.
        environment::Environment::ServiceKey serviceKey()
        {
            return &typeid(ReflectionContext);
        }

        // Whether `type` is the class `name` or mentions it (an array element,
        // a type argument), compared by exact name.
        bool typeNamesClass(const ::types::UnifiedTypePtr& type, const std::string& name)
        {
            if (!type) return false;
            if (type->isArray()) return typeNamesClass(type->getElementType(), name);
            if (type->getName() == name) return true;
            for (const auto& argument : type->getTypeArguments())
            {
                if (typeNamesClass(argument, name)) return true;
            }
            return false;
        }
    }

    ReflectionContext::ReflectionContext() : epoch(takeEpoch())
    {
    }

    int64_t ReflectionContext::nextId()
    {
        if (nextSerial > ReflectionId::MAX_SERIAL)
        {
            throw errors::RuntimeException("Reflection handles exhausted in this environment");
        }
        return ReflectionId::make(epoch, nextSerial++);
    }

    void ReflectionContext::throwIfStale(int64_t id) const
    {
        const uint32_t idEpoch = ReflectionId::epochOf(id);
        const uint32_t serial = ReflectionId::serialOf(id);
        if (serial == 0)
        {
            return;
        }
        if (idEpoch == epoch)
        {
            if (serial < nextSerial && handleTypeMap.find(id) == handleTypeMap.end())
            {
                throw errors::RuntimeException("Stale reflection handle: its class was unloaded");
            }
            return;
        }
        if (std::find(pastEpochs.begin(), pastEpochs.end(), idEpoch) != pastEpochs.end())
        {
            throw errors::RuntimeException(
                "Stale reflection handle: issued before the environment was rebuilt (epoch " +
                std::to_string(idEpoch) + ", current " + std::to_string(epoch) + ")");
        }
        if (epochWasIssued(idEpoch))
        {
            throw errors::RuntimeException("Reflection handle belongs to another interpreter");
        }
    }

    void ReflectionContext::dropAll()
    {
        classHandles.clear();
        classToHandle.clear();
        fieldHandles.clear();
        methodHandles.clear();
        constructorHandles.clear();
        annotationHandles.clear();
        fieldKeyToHandle.clear();
        methodKeyToHandle.clear();
        fieldLookupKeyToHandle.clear();
        methodLookupKeyToHandle.clear();
        constructorLookupKeyToHandle.clear();
        constructorKeyToHandle.clear();
        annotationPtrToHandle.clear();
        handleTypeMap.clear();
        closedHandleReified.clear();
        canonicalStringToHandle.clear();
        arrayHandleTypes.clear();
    }

    void ReflectionContext::reset()
    {
        dropAll();
        pastEpochs.push_back(epoch);
        epoch = takeEpoch();
        nextSerial = 1;
    }

    ReflectionContext& ReflectionContext::install(environment::Environment& env)
    {
        if (auto* existing = find(env))
        {
            return *existing;
        }
        auto context = std::make_shared<ReflectionContext>();
        ReflectionContext* raw = context.get();
        environment::Environment::ServiceHooks hooks;
        hooks.onReset = [raw]() { raw->reset(); };
        hooks.onClassRemoved = [raw](const runtimeTypes::klass::ClassDefinition& classDef) {
            raw->onClassRemoved(classDef);
        };
        env.installService(serviceKey(), std::move(context), std::move(hooks));
        return *raw;
    }

    ReflectionContext* ReflectionContext::find(const environment::Environment& env)
    {
        return static_cast<ReflectionContext*>(env.findService(serviceKey()));
    }

    ReflectionContext& ReflectionContext::of(const environment::Environment& env)
    {
        if (auto* context = find(env))
        {
            return *context;
        }
        throw errors::RuntimeException("Reflection is not installed in this environment");
    }

    ReflectionContext& ReflectionContext::of(void* userData, const environment::NativeContext& ctx)
    {
        if (userData)
        {
            return *static_cast<ReflectionContext*>(userData);
        }
        if (ctx.env)
        {
            return of(*ctx.env);
        }
        throw errors::RuntimeException("Reflection is not available: the native call has no environment");
    }

    void ReflectionContext::collectHandlesOf(const runtimeTypes::klass::ClassDefinition& classDef,
                                             std::vector<int64_t>& classes, std::vector<int64_t>& others) const
    {
        const std::string& name = classDef.getName();
        std::unordered_set<int64_t> owned;
        for (const auto& [handle, definition] : classHandles)
        {
            auto closed = closedHandleReified.find(handle);
            if (definition.get() == &classDef ||
                (closed != closedHandleReified.end() && typeNamesClass(closed->second, name)))
            {
                owned.insert(handle);
            }
        }
        for (const auto& [handle, type] : arrayHandleTypes)
        {
            if (typeNamesClass(type, name)) owned.insert(handle);
        }
        for (const auto& [handle, info] : fieldHandles)
        {
            if (owned.count(info.classHandle)) others.push_back(handle);
        }
        for (const auto& [handle, info] : methodHandles)
        {
            if (owned.count(info.classHandle)) others.push_back(handle);
        }
        for (const auto& [handle, info] : constructorHandles)
        {
            if (owned.count(info.classHandle)) others.push_back(handle);
        }
        for (const auto& [handle, info] : annotationHandles)
        {
            if (owned.count(info.ownerClassHandle)) others.push_back(handle);
        }
        classes.assign(owned.begin(), owned.end());
    }

    void ReflectionContext::onClassRemoved(const runtimeTypes::klass::ClassDefinition& classDef)
    {
        std::vector<int64_t> classes;
        std::vector<int64_t> others;
        collectHandlesOf(classDef, classes, others);
        // Members first: their dedup keys name the class handle.
        for (int64_t handle : others)
        {
            releaseHandle(handle);
        }
        for (int64_t handle : classes)
        {
            releaseHandle(handle);
        }
    }

    void ReflectionContext::releaseHandle(int64_t handle)
    {
        auto typeIt = handleTypeMap.find(handle);
        if (typeIt == handleTypeMap.end())
        {
            return;
        }
        const HandleType type = typeIt->second;
        handleTypeMap.erase(typeIt);
        switch (type)
        {
        case HandleType::CLASS: releaseClassHandle(handle); break;
        case HandleType::FIELD: releaseFieldHandle(handle); break;
        case HandleType::METHOD: releaseMethodHandle(handle); break;
        case HandleType::CONSTRUCTOR: releaseConstructorHandle(handle); break;
        case HandleType::ANNOTATION: releaseAnnotationHandle(handle); break;
        }
    }

    void ReflectionContext::releaseClassHandle(int64_t handle)
    {
        // MYT-600: array handles live only in arrayHandleTypes.
        auto arrayIt = arrayHandleTypes.find(handle);
        if (arrayIt != arrayHandleTypes.end())
        {
            if (arrayIt->second)
            {
                canonicalStringToHandle.erase(arrayIt->second->toCanonicalString());
            }
            arrayHandleTypes.erase(arrayIt);
            return;
        }

        // Closed-form entries first, while the base definition is known.
        auto classIt = classHandles.find(handle);
        auto closedIt = closedHandleReified.find(handle);
        if (closedIt != closedHandleReified.end())
        {
            if (closedIt->second && classIt != classHandles.end())
            {
                canonicalStringToHandle.erase(
                    closedHandleKey(classIt->second.get(), closedIt->second->toCanonicalString()));
            }
            closedHandleReified.erase(closedIt);
        }

        if (classIt != classHandles.end())
        {
            // Only the open-form handle is in classToHandle.
            auto ownIt = classToHandle.find(classIt->second.get());
            if (ownIt != classToHandle.end() && ownIt->second == handle)
            {
                classToHandle.erase(ownIt);
            }
            classHandles.erase(classIt);
        }
    }

    void ReflectionContext::releaseFieldHandle(int64_t handle)
    {
        auto fieldIt = fieldHandles.find(handle);
        if (fieldIt == fieldHandles.end())
        {
            return;
        }
        const FieldHandleInfo& info = fieldIt->second;
        fieldKeyToHandle.erase(makeFieldKey(info.classHandle, info.fieldName));
        fieldLookupKeyToHandle.erase(FieldLookupKey{info.classHandle, true, info.fieldName});
        fieldLookupKeyToHandle.erase(FieldLookupKey{info.classHandle, false, info.fieldName});
        fieldHandles.erase(fieldIt);
    }

    void ReflectionContext::releaseMethodHandle(int64_t handle)
    {
        auto methodIt = methodHandles.find(handle);
        if (methodIt == methodHandles.end())
        {
            return;
        }
        const MethodHandleInfo& info = methodIt->second;
        if (info.method)
        {
            std::vector<std::string> paramTypes;
            for (const auto& param : info.method->getParameters())
            {
                paramTypes.push_back(param.second.toString());
            }
            methodKeyToHandle.erase(makeMethodKey(info.classHandle, info.methodName, paramTypes));
            methodLookupKeyToHandle.erase(MethodLookupKey{info.classHandle, info.userParamCount, true, info.methodName});
            methodLookupKeyToHandle.erase(MethodLookupKey{info.classHandle, info.userParamCount, false, info.methodName});
        }
        methodHandles.erase(methodIt);
    }

    void ReflectionContext::releaseConstructorHandle(int64_t handle)
    {
        auto ctorIt = constructorHandles.find(handle);
        if (ctorIt == constructorHandles.end())
        {
            return;
        }
        const ConstructorHandleInfo& info = ctorIt->second;
        constructorKeyToHandle.erase(makeConstructorKey(info.classHandle, info.constructorIndex));
        if (info.constructor)
        {
            const size_t count = info.constructor->getParameterCount();
            constructorLookupKeyToHandle.erase(ConstructorLookupKey{info.classHandle, count, true});
            constructorLookupKeyToHandle.erase(ConstructorLookupKey{info.classHandle, count, false});
        }
        constructorHandles.erase(ctorIt);
    }

    void ReflectionContext::releaseAnnotationHandle(int64_t handle)
    {
        auto annoIt = annotationHandles.find(handle);
        if (annoIt == annotationHandles.end())
        {
            return;
        }
        if (annoIt->second.annotation)
        {
            annotationPtrToHandle.erase(reinterpret_cast<std::uintptr_t>(annoIt->second.annotation.get()));
        }
        annotationHandles.erase(annoIt);
    }
}

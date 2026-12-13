#include "ReflectionContext.hpp"
#include <cstddef>
#include <stdexcept>
#include "../../types/ReifiedTypeRegistry.hpp"

namespace reflection
{
    int64_t ReflectionContext::registerClass(
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef)
    {
        if (!classDef)
        {
            throw std::invalid_argument("registerClass: classDef cannot be null");
        }

        auto it = classToHandle.find(classDef.get());
        if (it != classToHandle.end())
        {
            return it->second;
        }

        int64_t handle = nextId();
        classHandles[handle] = classDef;
        classToHandle[classDef.get()] = handle;
        handleTypeMap[handle] = HandleType::CLASS;

        return handle;
    }

    std::shared_ptr<runtimeTypes::klass::ClassDefinition> ReflectionContext::getClass(int64_t handle) const
    {
        auto it = classHandles.find(handle);
        if (it != classHandles.end())
        {
            return it->second;
        }
        throwIfStale(handle);
        return nullptr;
    }

    int64_t ReflectionContext::findClassHandle(const runtimeTypes::klass::ClassDefinition* classDef) const
    {
        auto it = classToHandle.find(classDef);
        if (it != classToHandle.end())
        {
            return it->second;
        }
        return -1;
    }

    int64_t ReflectionContext::getOrCreateClassHandle(
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef)
    {
        if (!classDef)
        {
            throw std::invalid_argument("getOrCreateClassHandle: classDef cannot be null");
        }

        int64_t existingHandle = findClassHandle(classDef.get());
        if (existingHandle != -1)
        {
            return existingHandle;
        }

        return registerClass(classDef);
    }

    FieldHandleInfo ReflectionContext::getField(int64_t handle) const
    {
        if (const auto* record = members.field(handle))
        {
            return *record;
        }
        throwIfStale(handle);
        return FieldHandleInfo{};
    }

    MethodHandleInfo ReflectionContext::getMethod(int64_t handle) const
    {
        if (const auto* record = members.method(handle))
        {
            return *record;
        }
        throwIfStale(handle);
        return MethodHandleInfo{};
    }

    ConstructorHandleInfo ReflectionContext::getConstructor(int64_t handle) const
    {
        if (const auto* record = members.constructor(handle))
        {
            return *record;
        }
        throwIfStale(handle);
        return ConstructorHandleInfo{};
    }
}

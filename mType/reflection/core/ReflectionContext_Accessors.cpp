#include "ReflectionContext.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include "../../types/ReifiedTypeRegistry.hpp"

namespace reflection
{
    int64_t ReflectionContext::getOrCreateClosedClassHandle(
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& baseDef,
        const ::types::UnifiedTypePtr& reified)
    {
        if (!baseDef)
        {
            throw std::invalid_argument("getOrCreateClosedClassHandle: baseDef cannot be null");
        }
        if (!reified)
        {
            throw std::invalid_argument("getOrCreateClosedClassHandle: reified cannot be null");
        }

        const std::string canonical = closedHandleKey(baseDef.get(), reified->toCanonicalString());

        auto it = canonicalStringToHandle.find(canonical);
        if (it != canonicalStringToHandle.end())
        {
            return it->second;
        }

        // Closed handles still point at the base ClassDefinition in classHandles
        // so every existing native that does `getClass(handle)` keeps working
        // on a closed handle. classToHandle holds open-form handles only, which
        // keeps open and closed handles distinct (forName("Box") vs "Box<Int>").
        int64_t handle = nextId();
        classHandles[handle] = baseDef;
        closedHandleReified[handle] = reified;
        canonicalStringToHandle[canonical] = handle;
        handleTypeMap[handle] = HandleType::CLASS;

        return handle;
    }

    ::types::UnifiedTypePtr ReflectionContext::getReifiedType(int64_t handle) const
    {
        auto it = closedHandleReified.find(handle);
        if (it != closedHandleReified.end())
        {
            return it->second;
        }
        throwIfStale(handle);
        return nullptr;
    }

    bool ReflectionContext::isClosedHandle(int64_t handle) const
    {
        return getReifiedType(handle) != nullptr;
    }

    int64_t ReflectionContext::getOrCreateArrayClassHandle(const ::types::UnifiedTypePtr& arrayType)
    {
        if (!arrayType || !arrayType->isArray())
        {
            throw std::invalid_argument("getOrCreateArrayClassHandle: an array type is required");
        }

        const std::string canonical = arrayType->toCanonicalString();
        auto it = canonicalStringToHandle.find(canonical);
        if (it != canonicalStringToHandle.end())
        {
            return it->second;
        }

        int64_t handle = nextId();
        arrayHandleTypes[handle] = arrayType;
        canonicalStringToHandle[canonical] = handle;
        handleTypeMap[handle] = HandleType::CLASS;
        return handle;
    }

    ::types::UnifiedTypePtr ReflectionContext::getArrayType(int64_t handle) const
    {
        auto it = arrayHandleTypes.find(handle);
        if (it != arrayHandleTypes.end())
        {
            return it->second;
        }
        throwIfStale(handle);
        return nullptr;
    }

    const FieldHandleInfo* ReflectionContext::getFieldInfo(int64_t handle) const
    {
        if (const auto* record = members.field(handle))
        {
            return record;
        }
        throwIfStale(handle);
        return nullptr;
    }

    const MethodHandleInfo* ReflectionContext::getMethodInfo(int64_t handle) const
    {
        if (const auto* record = members.method(handle))
        {
            return record;
        }
        throwIfStale(handle);
        return nullptr;
    }

    const ConstructorHandleInfo* ReflectionContext::getConstructorInfo(int64_t handle) const
    {
        if (const auto* record = members.constructor(handle))
        {
            return record;
        }
        throwIfStale(handle);
        return nullptr;
    }

    int64_t ReflectionContext::registerAnnotation(
        const std::shared_ptr<ast::nodes::annotations::AnnotationNode>& annotation,
        const std::string& annotationName, int64_t ownerClassHandle)
    {
        if (!annotation)
        {
            throw std::invalid_argument("registerAnnotation: annotation cannot be null");
        }

        std::uintptr_t ptrKey = reinterpret_cast<std::uintptr_t>(annotation.get());
        auto it = annotationPtrToHandle.find(ptrKey);
        if (it != annotationPtrToHandle.end())
        {
            return it->second;
        }

        int64_t handle = nextId();
        annotationHandles[handle] = AnnotationHandleInfo{annotation, annotationName, ownerClassHandle};
        annotationPtrToHandle[ptrKey] = handle;
        handleTypeMap[handle] = HandleType::ANNOTATION;

        return handle;
    }

    AnnotationHandleInfo ReflectionContext::getAnnotation(int64_t handle) const
    {
        auto it = annotationHandles.find(handle);
        if (it != annotationHandles.end())
        {
            return it->second;
        }
        throwIfStale(handle);
        return AnnotationHandleInfo{nullptr, "", 0};
    }

    size_t ReflectionContext::getTotalHandleCount() const
    {
        return classHandles.size() + members.size() + annotationHandles.size();
    }

    std::string ReflectionContext::closedHandleKey(const runtimeTypes::klass::ClassDefinition* baseDef,
                                                   const std::string& canonical)
    {
        // '@' cannot occur in a type's canonical string (nor in an array
        // handle's, which shares the map).
        return canonical + "@" + std::to_string(reinterpret_cast<std::uintptr_t>(baseDef));
    }
}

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

    value::Value* ReflectionContext::annotationObjectSlot(int64_t handle)
    {
        auto it = annotationHandles.find(handle);
        if (it != annotationHandles.end())
        {
            return &it->second.object;
        }
        throwIfStale(handle);
        return nullptr;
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
        return classHandles.size() + typeMirrors.size() + members.size() + annotationHandles.size();
    }

    std::string ReflectionContext::closedHandleKey(const void* baseDef, const std::string& canonical)
    {
        // '@' cannot occur in a type's canonical string (nor in an array or
        // primitive handle's, which share the map).
        return canonical + "@" + std::to_string(reinterpret_cast<std::uintptr_t>(baseDef));
    }

    std::unordered_map<std::string, ::types::UnifiedTypePtr> ReflectionContext::typeSubstitutionOf(
        int64_t classHandle) const
    {
        std::unordered_map<std::string, ::types::UnifiedTypePtr> substitution;
        auto reified = getReifiedType(classHandle);
        auto classDef = getClass(classHandle);
        if (!reified || !classDef)
        {
            return substitution;
        }
        const auto& parameters = classDef->getGenericParameters();
        const auto& arguments = reified->getTypeArguments();
        for (size_t i = 0; i < parameters.size() && i < arguments.size(); ++i)
        {
            substitution[parameters[i].name] = arguments[i];
        }
        return substitution;
    }

    std::unordered_map<std::string, std::string> ReflectionContext::typeBindingsOf(int64_t classHandle) const
    {
        // toString, not toCanonicalString: runtime type names join type
        // arguments with ", " and are compared as strings.
        std::unordered_map<std::string, std::string> bindings;
        for (const auto& [name, type] : typeSubstitutionOf(classHandle))
        {
            if (type) bindings[name] = type->toString();
        }
        return bindings;
    }
}

#include "ReflectionArrayMirror.hpp"
#include "ReflectionHandle.hpp"
#include "../environment/registry/ClassRegistry.hpp"
#include "../errors/RuntimeException.hpp"
#include "../types/ReifiedTypeRegistry.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ValueShim.hpp"

namespace reflection::array_mirror
{
    ::types::UnifiedTypePtr typeOf(int64_t classHandle)
    {
        return ReflectionHandleRegistry::instance().getArrayType(classHandle);
    }

    std::string name(const ::types::UnifiedTypePtr& arrayType)
    {
        return arrayType->toCanonicalString();
    }

    std::string rawName(const ::types::UnifiedTypePtr& arrayType)
    {
        if (arrayType->isArray())
        {
            return rawName(arrayType->getElementType()) + "[]";
        }
        return arrayType->getName();
    }

    value::Value emptyStringArray()
    {
        return std::make_shared<value::NativeArray>(0, value::ValueType::STRING);
    }

    value::Value emptyHandleArray()
    {
        return std::make_shared<value::NativeArray>(0, value::ValueType::INT);
    }

    int64_t mirrorHandleFor(const ::types::UnifiedTypePtr& type,
                            const std::shared_ptr<environment::Environment>& env)
    {
        auto& registry = ReflectionHandleRegistry::instance();
        if (type->isArray())
        {
            // Intern: only the outermost type of a resolved array is interned.
            auto interned = env->getClassRegistry()->getReifiedTypeRegistry()->intern(type);
            return registry.getOrCreateArrayClassHandle(interned);
        }
        if (type->isPrimitive())
        {
            throw errors::RuntimeException(
                "Primitive types have no Class mirror yet: '" + type->toCanonicalString() + "'");
        }

        auto classDef = env->findClass(type->getName());
        if (!classDef)
        {
            throw errors::RuntimeException("Class not found: " + type->getName());
        }
        // Nested closed forms (List<Int> inside Map<String,List<Int>>) get a
        // closed handle so callers can keep introspecting.
        return type->isParameterized()
            ? registry.getOrCreateClosedClassHandle(classDef, type)
            : registry.getOrCreateClassHandle(classDef);
    }

    int64_t objectHandle(const std::shared_ptr<environment::Environment>& env)
    {
        auto objectClass = env ? env->findClass("Object") : nullptr;
        return objectClass ? ReflectionHandleRegistry::instance().getOrCreateClassHandle(objectClass) : 0;
    }

    bool isAssignableFrom(int64_t targetHandle, int64_t sourceHandle)
    {
        if (targetHandle == sourceHandle)
        {
            return true;
        }
        // Arrays are Object subtypes (MYT-281); array-to-array covariance is
        // left to MYT-544's Assignability, matching the exact runtime isClassOf.
        auto& registry = ReflectionHandleRegistry::instance();
        auto targetClass = registry.getClass(targetHandle);
        return typeOf(sourceHandle) && targetClass && targetClass->getName() == "Object";
    }
}

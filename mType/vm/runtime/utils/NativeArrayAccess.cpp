#include "NativeArrayAccess.hpp"
#include "CastCompatibility.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/ClassRegistry.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        bool isPrimitiveElement(value::ValueType type)
        {
            return type == value::ValueType::INT || type == value::ValueType::FLOAT ||
                   type == value::ValueType::STRING || type == value::ValueType::BOOL;
        }

        // `actual` extends `expected` (a superclass at any depth), or
        // implements the interface `expected` directly.
        bool elementClassFits(const environment::Environment* env, const std::string& actual,
                              const std::string& expected)
        {
            if (!env)
            {
                return false;
            }
            auto classRegistry = env->getClassRegistry();
            auto actualClass = classRegistry->findClass(actual);
            if (!actualClass)
            {
                return false;
            }
            // MYT-498: a generic parent ("Base<Tag>") is registered as Base.
            for (auto current = actualClass; current && current->hasParentClass();
                 current = classRegistry->findClass(
                     ::types::TypeConversionUtils::extractBaseTypeName(current->getParentClassName())))
            {
                if (::types::TypeConversionUtils::extractBaseTypeName(current->getParentClassName()) == expected)
                {
                    return true;
                }
            }
            if (!env->getInterfaceRegistry()->findInterface(expected))
            {
                return false;
            }
            for (const auto& implemented : actualClass->getImplementedInterfaces())
            {
                if (implemented == expected)
                {
                    return true;
                }
            }
            return false;
        }

        // An array stored over a slot that already holds an array must have
        // that array's element type (or, for object arrays, a subtype of it).
        bool checkArrayIntoArraySlot(const value::NativeArray& array, size_t index,
                                     const value::NativeArray& incoming,
                                     const environment::Environment* env, std::string& error)
        {
            value::Value existingElement = array.get(index);
            if (!value::isNativeArray(existingElement))
            {
                return true;
            }
            auto existing = value::asNativeArray(existingElement);
            const std::string& expected = existing->getElementTypeName();
            const std::string& actual = incoming.getElementTypeName();
            if (expected == actual)
            {
                return true;
            }
            const std::string mismatch = "Array element type mismatch: cannot assign " + actual +
                                         "[] to slot expecting " + expected + "[]";
            if (isPrimitiveElement(incoming.getElementType()))
            {
                error = mismatch;
                return false;
            }
            if (incoming.getElementType() == value::ValueType::OBJECT &&
                existing->getElementType() == value::ValueType::OBJECT &&
                !elementClassFits(env, actual, expected))
            {
                error = mismatch + " (not compatible types)";
                return false;
            }
            return true;
        }
    }

    bool NativeArrayAccess::checkStore(const value::NativeArray& array, size_t index, const value::Value& value,
                                       const environment::Environment* env, std::string& error)
    {
        if (array.getElementType() != value::ValueType::OBJECT)
        {
            return true;
        }
        const std::string& expectedTypeName = array.getElementTypeName();

        // MYT-281: `Object[]` is the universal heap-typed slot.
        if (expectedTypeName != "Object" && value::isNativeArray(value) &&
            !checkArrayIntoArraySlot(array, index, *value::asNativeArray(value), env, error))
        {
            return false;
        }

        // Strict only for a parameterized element type (`Box<Int>[]`). A
        // type argument that is not known on either side (an object built in
        // generic code where T was unbound, or an array created there as
        // `new Box<T>[n]`) proves no mismatch, as for a cast (CastCompatibility).
        if (expectedTypeName.find('<') != std::string::npos && value::isObject(value))
        {
            const std::string actualTypeName = value::asObject(value)->getFullTypeName();
            if (expectedTypeName != actualTypeName &&
                !CastCompatibility::hasUnknownTypeArguments(actualTypeName, env) &&
                !CastCompatibility::hasUnknownTypeArguments(expectedTypeName, env))
            {
                error = "Array element type mismatch: cannot assign " + actualTypeName +
                        " to array of type " + expectedTypeName + "[]";
                return false;
            }
        }
        return true;
    }
}

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include "../../environment/registry/FieldDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../environment/registry/ConstructorDefinition.hpp"
#include "../../value/ValueType.hpp"

namespace reflection
{
    class InvocationPlan;

    /**
     * @brief MYT-542: the records behind member mirrors
     *
     * A member mirror is identified by (declaring class, definition): the
     * same field, method or constructor reached through a subclass, through
     * its declaring class or through a listing is one record with one id.
     * `declaringClass` is the open-form class handle of the class that
     * declares the member (for a member reached through a closed Box<Int>
     * it is the open Box handle; closed-generic member views are MYT-558).
     *
     * Records are stored by value in node-based maps (MirrorRegistry), so
     * their addresses stay stable while they live.
     *
     * MYT-543: `mirror` is the record's canonical script object (a Field,
     * Method or Constructor of lib/reflect), built on first use and handed
     * out for every lookup of the member; empty until then. The record owns
     * it: dropping the record (rebuild, unload) drops the object's last
     * native reference.
     *
     * MYT-550: `invocation` is the record's InvocationPlan (parameter checks
     * and the cached call target), built on the first invoke; mutable
     * because records are handed out const. MYT-553: a field's holds the one
     * check Field.set converts its value with, built on the first get or set.
     *
     * MYT-551 (D2): a constructor is not inherited, but it is reached through
     * an open or a closed class: `instantiatedClass` is the class handle it
     * was looked up through (Box<Int>), which is the class it instantiates
     * and part of its identity (MemberKey); `declaringClass` stays the open
     * handle (getDeclaringClass() is Box).
     */
    struct FieldMirror
    {
        std::shared_ptr<runtimeTypes::klass::FieldDefinition> field;
        int64_t declaringClass = -1;
        std::string fieldName;
        value::Value mirror;
        mutable std::shared_ptr<InvocationPlan> invocation;
    };

    struct MethodMirror
    {
        std::shared_ptr<runtimeTypes::klass::MethodDefinition> method;
        int64_t declaringClass = -1;
        std::string methodName;
        size_t userParamCount = 0;
        value::Value mirror;
        mutable std::shared_ptr<InvocationPlan> invocation;
    };

    struct ConstructorMirror
    {
        std::shared_ptr<runtimeTypes::klass::ConstructorDefinition> constructor;
        int64_t declaringClass = -1;
        value::Value mirror;
        int64_t instantiatedClass = -1;
        mutable std::shared_ptr<InvocationPlan> invocation;
    };

    /**
     * @brief Identity of a member mirror. Keying on the definition pointer
     * is safe: the record holds a shared_ptr to that definition, so the
     * address cannot be reused while the key exists.
     */
    struct MemberKey
    {
        int64_t declaringClass;
        const void* definition;

        bool operator==(const MemberKey& other) const
        {
            return declaringClass == other.declaringClass && definition == other.definition;
        }
    };

    struct MemberKeyHash
    {
        size_t operator()(const MemberKey& key) const
        {
            const size_t seed = std::hash<int64_t>{}(key.declaringClass);
            return seed ^ (std::hash<const void*>{}(key.definition) + 0x9e3779b97f4a7c15ull + (seed << 6) + (seed >> 2));
        }
    };
}

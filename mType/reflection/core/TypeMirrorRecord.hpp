#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../environment/registry/MethodDefinition.hpp"
#include "../../types/UnifiedType.hpp"

namespace reflection
{
    /// MYT-544: the kinds of Class mirror with no ClassDefinition behind them.
    enum class TypeMirrorKind : uint8_t
    {
        Array,
        Interface,
        Primitive,
        TypeParameter,
        Promise
    };

    /// MYT-653: the built-in async type. A class or interface the program
    /// declares under this name wins (TypeMirrorFactory::handleFor).
    inline constexpr const char* BUILTIN_PROMISE_NAME = "Promise";

    /**
     * @brief MYT-544: the record behind a Class handle that is not a class
     *
     * Every kind is a HandleType::CLASS handle and its script mirror is the
     * reflect library's one Class type (MYT-40: one Class, like System.Type).
     *
     *  - Array (MYT-600): `type` is the interned array type ("Num[]").
     *  - Interface: `iface` is the definition, held weakly (the registry owns
     *    it and drops an unused interface after a run, ScriptInterpreter::
     *    runScript); `ifaceIdentity` its address, to match it on removal;
     *    `type` the interface type, with arguments for a closed one
     *    ("Comparable<Int>"); `openHandle` the open interface's handle (its
     *    own for the open one). `methods` are the abstract methods its mirror
     *    lists, built on first use (InterfaceMemberLookup).
     *  - Primitive: `type` is int, float, bool, string, void or lambda.
     *  - Promise (MYT-653): the built-in type of an async method's result,
     *    which has no class or interface behind it. `type` is "Promise"
     *    (open) or the closed type ("Promise<Done>"); `openHandle` is the
     *    open one's handle (its own for the open one). Final, generic in one
     *    T, a subtype of Object, with no members.
     *  - TypeParameter: `name` and `bounds` as declared, `index` among the
     *    declarer's type parameters. `declarer` (a ClassDefinition,
     *    InterfaceDefinition or MethodDefinition) with `index` is the
     *    identity: T of Box and T of List share the name, not the declarer.
     *    `declarerHandle` is the declarer's mirror id; `ownerHandle` the class
     *    or interface whose removal drops the record; `iface` is set when an
     *    interface declares it.
     */
    struct TypeMirrorRecord
    {
        TypeMirrorKind kind = TypeMirrorKind::Array;
        ::types::UnifiedTypePtr type;
        std::weak_ptr<runtimeTypes::klass::InterfaceDefinition> iface;
        const void* ifaceIdentity = nullptr;
        int64_t openHandle = 0;
        const void* declarer = nullptr;
        int64_t declarerHandle = 0;
        int64_t ownerHandle = 0;
        size_t index = 0;
        std::string name;
        std::vector<std::string> bounds;
        std::vector<std::shared_ptr<runtimeTypes::klass::MethodDefinition>> methods;
        bool methodsBuilt = false;
    };

    /// MYT-544: what identifies a type-parameter mirror and what it records.
    struct TypeParameterSpec
    {
        const void* declarer = nullptr;
        size_t index = 0;
        int64_t declarerHandle = 0;
        int64_t ownerHandle = 0;
        std::string name;
        std::vector<std::string> bounds;
        std::weak_ptr<runtimeTypes::klass::InterfaceDefinition> iface;
    };
}

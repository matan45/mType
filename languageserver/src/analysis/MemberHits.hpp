#pragma once

#include "../../../mType/ast/AccessModifier.hpp"
#include "../../../mType/types/UnifiedType.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace runtimeTypes::klass
{
    class MethodDefinition;
    class FieldDefinition;
    struct MethodSignature;
}

namespace mtype::lsp::analysis
{
    // Generic parameter name -> concrete type string, as bound by the
    // `extends` / `implements` clauses walked to reach the declaring type
    // (e.g. `IntBox extends Box<Int>` gives Box's members {T: "Int"}).
    using TypeArgMap = std::unordered_map<std::string, std::string>;

    // MYT-425 — one method found while walking a type hierarchy, already
    // shaped for display: parameter and return types are substituted with
    // `typeArgs`, and an implicit leading `this` is never included.
    struct MethodHit
    {
        std::string owner;  // declaring class / interface (base name)
        std::string name;
        std::vector<std::pair<std::string, std::string>> params;  // (name, display type)
        std::string returnType;                                   // display; "" if unknown
        ::types::UnifiedTypePtr declaredReturn;                   // unsubstituted, may be null
        TypeArgMap typeArgs;
        ast::AccessModifier access = ast::AccessModifier::PUBLIC;
        bool isStatic = false;
        // Null for an interface method signature.
        std::shared_ptr<runtimeTypes::klass::MethodDefinition> method;
        // MYT-497 — hierarchy distance from the receiver, for completion
        // ranking: 0 = the receiver's own class, +1 per `extends` hop (Object
        // is the last link); interface signatures rank after the class chain.
        int depth = 0;
    };

    struct FieldHit
    {
        std::string owner;
        std::string name;
        std::string type;  // display, substituted
        TypeArgMap typeArgs;
        ast::AccessModifier access = ast::AccessModifier::PRIVATE;
        bool isStatic = false;
        std::shared_ptr<runtimeTypes::klass::FieldDefinition> field;
        int depth = 0;  // MYT-497 — as MethodHit::depth
    };

    MethodHit makeMethodHit(const std::string& owner,
                            const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method,
                            const TypeArgMap& typeArgs);

    // Interface members are always PUBLIC instance methods.
    MethodHit makeSignatureHit(const std::string& owner,
                               const runtimeTypes::klass::MethodSignature& signature,
                               const TypeArgMap& typeArgs);

    FieldHit makeFieldHit(const std::string& owner,
                          const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& field,
                          const TypeArgMap& typeArgs);

    // `name(T1,T2)` over the substituted parameter types. Two hits with the
    // same key are one method seen at two levels (an override); the first
    // one seen — the most-derived — wins.
    std::string overrideKey(const MethodHit& hit);

    // Replaces generic parameters in a type spelling, recursing through
    // nested arguments and arrays (`List<T[]>` -> `List<Int[]>`); arguments
    // print as `Map<K, V>`. Identity when `typeArgs` is empty or the
    // spelling doesn't parse (analysis/TypeNames).
    std::string substituteTypeName(const std::string& type, const TypeArgMap& typeArgs);
}

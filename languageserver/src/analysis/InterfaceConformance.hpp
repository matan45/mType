#pragma once

#include "MemberHits.hpp"

#include "../../../mType/environment/registry/InterfaceDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceRegistry.hpp"
#include "../../../mType/types/TypeSubstitutionService.hpp"

#include <functional>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class MethodDefinition;
}

namespace mtype::lsp::analysis
{
    class TypeHierarchy;

    // MYT-361 — every method an `implements` entry requires: the interface's
    // own signatures plus those of every interface it extends, with generic
    // arguments substituted (e.g. `implements Predicate<Animal>` requires
    // `test(Animal): bool`). Signatures already in `emitted` (by name and
    // parameter types) are skipped. MYT-756 — a method's own type parameters come
    // with their bounds; one named like a type of the implementing class, or like
    // one of `classTypeParameters`, is renamed (`T` to `T1`).
    void collectInterfaceSignatures(
        const std::string& interfaceName,
        const std::shared_ptr<runtimeTypes::klass::InterfaceRegistry>& registry,
        std::vector<runtimeTypes::klass::MethodSignature>& out,
        std::unordered_set<std::string>& emitted,
        const ::types::TypeSubstitutionService& subst,
        const std::unordered_set<std::string>& classTypeParameters = {});

    // MYT-361 — `candidate` satisfies the (already substituted) interface
    // signature: same parameter types and return type. MYT-742 — as in the
    // compiler, a parameter may take null where the interface's does not, and
    // the interface's result may be null where the method's is not. MYT-594 — `ownerArgs`
    // maps the declaring class's type parameters into the implementing class's
    // scope, so an inherited `get(): E` from `AbstractColl<E>` matches `get(): T`
    // when seen from `ArrayColl<T> extends AbstractColl<T>`.
    bool overloadMatchesSignature(
        const runtimeTypes::klass::MethodDefinition& candidate,
        const runtimeTypes::klass::MethodSignature& sig,
        const TypeArgMap& ownerArgs);

    // `candidate` takes the parameters of the interface signature, whatever
    // their nullability and its return type: another method with them could
    // not stand beside it.
    bool overloadHasParametersOf(
        const runtimeTypes::klass::MethodDefinition& candidate,
        const runtimeTypes::klass::MethodSignature& sig,
        const TypeArgMap& ownerArgs);

    using OverloadMatcher = std::function<bool(const runtimeTypes::klass::MethodDefinition& method,
                                               const TypeArgMap& ownerArgs)>;

    // MYT-594 — `cls` or one of its ancestor classes (Object included) provides
    // `methodName`. Most-derived first; the first overload `matches` accepts
    // decides. Interface signatures never count, because only class links are
    // walked. An abstract provider satisfies an abstract class only, the same
    // rule as the compiler's implements-check (InterfaceRegistrar_Implements.cpp).
    //
    // Known differences from the compiler, which takes the first overload of
    // the most-derived class that declares the name (the MYT-581 seam) and
    // requires `public`: the LSP accepts any matching overload and does not
    // check access.
    bool classChainProvides(
        const TypeHierarchy& hierarchy,
        const runtimeTypes::klass::ClassDefinition& cls,
        const std::string& methodName,
        const OverloadMatcher& matches);
}

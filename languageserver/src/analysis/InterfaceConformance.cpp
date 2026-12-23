#include "InterfaceConformance.hpp"
#include "InterfaceHierarchyWalker.hpp"
#include "TypeHierarchy.hpp"

#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"
#include "../../../mType/types/UnifiedType.hpp"

#include <cstddef>
#include <string>
#include <utility>

namespace mtype::lsp::analysis
{
    namespace
    {
        // MYT-361 — strip whitespace so generic-arg formatting differences
        // ("List<String, Int>" vs "List<String,Int>") don't break equality.
        // As in the engine, a nested `?` does not count (`Bag<Apple?>`).
        std::string normalizeTypeString(const std::string& typeStr)
        {
            std::string normalized;
            normalized.reserve(typeStr.size());
            for (char c : ::types::TypeConversionUtils::eraseNullableArguments(typeStr)) {
                if (c != ' ') normalized += c;
            }
            return normalized;
        }

        std::string typeToString(const ::types::UnifiedTypePtr& type)
        {
            return type ? type->toString() : std::string();
        }

        std::string candidateReturnType(const runtimeTypes::klass::MethodDefinition& candidate)
        {
            if (candidate.getUnifiedReturnType()) {
                return candidate.getUnifiedReturnType()->toString();
            }
            return ::types::TypeConversionUtils::getTypeDisplayName(candidate.getReturnType());
        }
    }

    void collectInterfaceSignatures(
        const std::string& interfaceName,
        const std::shared_ptr<runtimeTypes::klass::InterfaceRegistry>& registry,
        std::vector<runtimeTypes::klass::MethodSignature>& out,
        std::unordered_set<std::string>& emitted,
        const ::types::TypeSubstitutionService& subst)
    {
        walkInterfaceHierarchy(interfaceName, registry, subst,
            [&](const runtimeTypes::klass::InterfaceDefinition& iface,
                const std::unordered_map<std::string, std::string>& substitutions) {
                for (const auto& sig : iface.getMethodSignatures()) {
                    const std::string key = sig.name + "/" + std::to_string(sig.parameters.size());
                    if (!emitted.insert(key).second) continue;

                    runtimeTypes::klass::MethodSignature substituted;
                    substituted.name = sig.name;
                    substituted.genericParameters = sig.genericParameters;

                    // MYT-496 — substituteTypeName, not the engine's
                    // resolveGenericType (which mangled `List<T[]>`).
                    if (sig.returnType) {
                        substituted.returnType = ::types::UnifiedType::classType(
                            substituteTypeName(sig.returnType->toString(), substitutions));
                    }
                    for (const auto& [pname, ptype] : sig.parameters) {
                        ::types::UnifiedTypePtr newType;
                        if (ptype) {
                            newType = ::types::UnifiedType::classType(
                                substituteTypeName(ptype->toString(), substitutions));
                        }
                        substituted.parameters.emplace_back(pname, newType);
                    }

                    out.push_back(std::move(substituted));
                }
            });
    }

    bool overloadMatchesSignature(
        const runtimeTypes::klass::MethodDefinition& candidate,
        const runtimeTypes::klass::MethodSignature& sig,
        const TypeArgMap& ownerArgs)
    {
        // Engine-built definitions (ClassRegistrar, ObjectClassBootstrap, .mtc
        // stubs) name their receiver parameter `this`; the LSP's own
        // SymbolRegistrationVisitor never adds one. Strip it by NAME only: an
        // arity guess would also strip a real first parameter
        // (`link(Node other, int w)` would match `link(int)`). Unified
        // parameters never carry `this`, so they are indexed without the offset.
        const auto& candidateParams = candidate.getParameters();
        const size_t paramOffset =
            (!candidateParams.empty() && candidateParams.front().first == "this") ? 1 : 0;
        if (candidateParams.size() - paramOffset != sig.parameters.size()) return false;

        // MYT-630 (as the engine's implements-check): the methods' own type
        // parameters match by position, so `<A> id(A x)` implements
        // `<T> id(T x)`. Both sides are renamed to the same placeholders. A
        // definition loaded from metadata records no names: by name, as before.
        TypeArgMap signatureRenamed;
        TypeArgMap candidateRenamed;
        if (candidate.hasKnownTypeParameterNames()) {
            const auto& candidateTypeParams = candidate.getGenericTypeParameters();
            if (candidateTypeParams.size() != sig.genericParameters.size()) return false;
            for (size_t i = 0; i < candidateTypeParams.size(); ++i) {
                // An identifier: substituteTypeName leaves a type it cannot
                // parse as written, and must still substitute ownerArgs.
                const std::string placeholder = "__MethodTypeParam" + std::to_string(i);
                signatureRenamed[sig.genericParameters[i].name] = placeholder;
                candidateRenamed[candidateTypeParams[i].name] = placeholder;
            }
        }
        auto signatureText = [&](const ::types::UnifiedTypePtr& type) {
            const std::string text = typeToString(type);
            return normalizeTypeString(signatureRenamed.empty() ? text : substituteTypeName(text, signatureRenamed));
        };
        auto candidateText = [&](const std::string& text) {
            const std::string own = candidateRenamed.empty() ? text : substituteTypeName(text, candidateRenamed);
            return normalizeTypeString(substituteTypeName(own, ownerArgs));
        };

        const auto& unifiedParams = candidate.getUnifiedParameters();
        for (size_t i = 0; i < sig.parameters.size(); ++i) {
            const std::string candidateType = (i < unifiedParams.size() && unifiedParams[i].second)
                ? unifiedParams[i].second->toString()
                : ::types::TypeConversionUtils::getTypeDisplayName(candidateParams[i + paramOffset].second);

            if (candidateText(candidateType) != signatureText(sig.parameters[i].second)) {
                return false;
            }
        }

        return candidateText(candidateReturnType(candidate)) == signatureText(sig.returnType);
    }

    bool classChainProvides(
        const TypeHierarchy& hierarchy,
        const runtimeTypes::klass::ClassDefinition& cls,
        const std::string& methodName,
        const OverloadMatcher& matches)
    {
        std::shared_ptr<runtimeTypes::klass::MethodDefinition> provider;
        hierarchy.forEachClass(cls.getName(), [&](const ClassLink& link) {
            for (const auto& method : link.cls->getAllInstanceMethodOverloads(methodName)) {
                if (method && matches(*method, link.typeArgs)) {
                    provider = method;
                    return false;  // most-derived match decides
                }
            }
            return true;
        });
        // An inherited abstract method implements nothing for a concrete class.
        return provider && (cls.isAbstract() || !provider->isAbstract());
    }
}

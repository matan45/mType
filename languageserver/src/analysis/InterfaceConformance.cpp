#include "InterfaceConformance.hpp"
#include "InterfaceHierarchyWalker.hpp"
#include "TypeHierarchy.hpp"

#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/environment/registry/OverrideSignature.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"
#include "../../../mType/types/UnifiedType.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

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

        // The type with the `?` that an engine-built definition keeps apart from it.
        std::string withDeclaredNull(std::string type, bool nullable)
        {
            if (nullable && !::types::TypeConversionUtils::isNullableType(type)) type += '?';
            return type;
        }

        std::string candidateReturnType(const runtimeTypes::klass::MethodDefinition& candidate)
        {
            return withDeclaredNull(candidate.getUnifiedReturnType()
                                        ? candidate.getUnifiedReturnType()->toString()
                                        : ::types::TypeConversionUtils::getTypeDisplayName(candidate.getReturnType()),
                                    candidate.isReturnNullable());
        }

        bool sameApartFromNullability(const std::string& left, const std::string& right)
        {
            using runtimeTypes::klass::OverrideSignature;
            return OverrideSignature::ignoringNullability(left) == OverrideSignature::ignoringNullability(right);
        }

        // MYT-596 — whether a `given` value can be used where `expected` is:
        // `Apple` as `Apple?`, not the other way round.
        bool standsIn(const std::string& given, const std::string& expected)
        {
            using ::types::TypeConversionUtils;
            return sameApartFromNullability(given, expected) &&
                   (!TypeConversionUtils::isNullableType(given) || TypeConversionUtils::isNullableType(expected));
        }

        // A method's types and an interface signature's, in one spelling.
        struct ComparedTypes
        {
            std::vector<std::string> candidateParams;
            std::vector<std::string> signatureParams;
            std::string candidateReturn;
            std::string signatureReturn;
        };

        // nullopt when the number of parameters or type parameters differs.
        std::optional<ComparedTypes> comparedTypes(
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
            if (candidateParams.size() - paramOffset != sig.parameters.size()) return std::nullopt;

            // MYT-630 (as the engine's implements-check): the methods' own type
            // parameters match by position, so `<A> id(A x)` implements
            // `<T> id(T x)`. Both sides are renamed to the same placeholders. A
            // definition loaded from metadata records no names: by name, as before.
            TypeArgMap signatureRenamed;
            TypeArgMap candidateRenamed;
            if (candidate.hasKnownTypeParameterNames()) {
                const auto& candidateTypeParams = candidate.getGenericTypeParameters();
                if (candidateTypeParams.size() != sig.genericParameters.size()) return std::nullopt;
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

            ComparedTypes types{{}, {}, candidateText(candidateReturnType(candidate)), signatureText(sig.returnType)};
            const auto& unifiedParams = candidate.getUnifiedParameters();
            for (size_t i = 0; i < sig.parameters.size(); ++i) {
                const std::string candidateType = (i < unifiedParams.size() && unifiedParams[i].second)
                    ? unifiedParams[i].second->toString()
                    : ::types::TypeConversionUtils::getTypeDisplayName(candidateParams[i + paramOffset].second);
                types.candidateParams.push_back(
                    candidateText(withDeclaredNull(candidateType, candidate.isParameterNullable(i))));
                types.signatureParams.push_back(signatureText(sig.parameters[i].second));
            }
            return types;
        }

        // The names in a type's text: `Map<K, V[]>` has Map, K and V.
        void addNames(const std::string& type, std::unordered_set<std::string>& names)
        {
            std::string name;
            for (const char c : type + ' ') {
                if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
                    name += c;
                } else if (!name.empty()) {
                    names.insert(std::move(name));
                    name.clear();
                }
            }
        }

        std::string unusedName(const std::string& name, const std::unordered_set<std::string>& used)
        {
            std::string candidate = name;
            for (int number = 1; used.count(candidate) > 0; ++number) {
                candidate = name + std::to_string(number);
            }
            return candidate;
        }

        ::types::UnifiedTypePtr substituted(const ::types::UnifiedTypePtr& type, const TypeArgMap& typeArgs)
        {
            if (!type) return nullptr;
            // MYT-496 — substituteTypeName, not the engine's resolveGenericType
            // (which mangled `List<T[]>`).
            return ::types::UnifiedType::classType(substituteTypeName(type->toString(), typeArgs));
        }

        // The signature as the implementing class sees it. Its own type
        // parameters may not hide a name that means something else there: the
        // class's `T` in `implements Repo<T>` is not the method's.
        runtimeTypes::klass::MethodSignature substitutedSignature(
            const runtimeTypes::klass::MethodSignature& sig,
            TypeArgMap typeArgs,
            std::unordered_set<std::string> usedNames)
        {
            for (const auto& [parameter, argument] : typeArgs) addNames(argument, usedNames);

            runtimeTypes::klass::MethodSignature result;
            result.name = sig.name;
            result.isAsync = sig.isAsync;
            result.genericParameters = sig.genericParameters;
            for (auto& parameter : result.genericParameters) {
                const std::string name = unusedName(parameter.name, usedNames);
                usedNames.insert(name);
                typeArgs[parameter.name] = name;
                parameter.name = name;
            }
            for (auto& parameter : result.genericParameters) {
                for (auto& bound : parameter.constraints) bound = substituteTypeName(bound, typeArgs);
            }
            result.returnType = substituted(sig.returnType, typeArgs);
            for (const auto& [name, type] : sig.parameters) {
                result.parameters.emplace_back(name, substituted(type, typeArgs));
            }
            return result;
        }
    }

    void collectInterfaceSignatures(
        const std::string& interfaceName,
        const std::shared_ptr<runtimeTypes::klass::InterfaceRegistry>& registry,
        std::vector<runtimeTypes::klass::MethodSignature>& out,
        std::unordered_set<std::string>& emitted,
        const ::types::TypeSubstitutionService& subst,
        const std::unordered_set<std::string>& classTypeParameters)
    {
        walkInterfaceHierarchy(interfaceName, registry, subst,
            [&](const runtimeTypes::klass::InterfaceDefinition& iface,
                const std::unordered_map<std::string, std::string>& substitutions) {
                for (const auto& declared : iface.getMethodSignatures()) {
                    auto sig = substitutedSignature(declared, substitutions, classTypeParameters);
                    std::string key = sig.name;
                    for (const auto& [name, type] : sig.parameters) key += "," + typeToString(type);

                    if (emitted.insert(key).second) out.push_back(std::move(sig));
                }
            });
    }

    bool overloadMatchesSignature(
        const runtimeTypes::klass::MethodDefinition& candidate,
        const runtimeTypes::klass::MethodSignature& sig,
        const TypeArgMap& ownerArgs)
    {
        const auto types = comparedTypes(candidate, sig, ownerArgs);
        // A caller holding the interface may pass what the interface accepts
        // and expects what it promises.
        return types && standsIn(types->candidateReturn, types->signatureReturn) &&
               std::equal(types->signatureParams.begin(), types->signatureParams.end(),
                          types->candidateParams.begin(), standsIn);
    }

    bool overloadHasParametersOf(
        const runtimeTypes::klass::MethodDefinition& candidate,
        const runtimeTypes::klass::MethodSignature& sig,
        const TypeArgMap& ownerArgs)
    {
        const auto types = comparedTypes(candidate, sig, ownerArgs);
        return types && std::equal(types->signatureParams.begin(), types->signatureParams.end(),
                                   types->candidateParams.begin(), sameApartFromNullability);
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

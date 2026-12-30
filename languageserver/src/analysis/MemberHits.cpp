#include "MemberHits.hpp"

#include "TypeNames.hpp"

#include "../../../mType/environment/registry/FieldDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"

#include <cctype>

namespace mtype::lsp::analysis
{
    namespace
    {
        std::string displayOf(const ::types::UnifiedTypePtr& type, value::ValueType fallback)
        {
            if (type) return type->toString();
            return ::types::TypeConversionUtils::getTypeDisplayName(fallback);
        }
    }

    std::string substituteTypeName(const std::string& type, const TypeArgMap& typeArgs)
    {
        if (typeArgs.empty() || type.empty()) return type;
        // MYT-496 — structural, not the engine's string resolveGenericType:
        // that splits at the first '[' and turns `List<T[]>` into
        // `List<>[]>`. A spelling that doesn't parse is left as written.
        auto parsed = unifiedTypeFromTypeName(type);
        if (!parsed) return type;
        return typeNameOf(substituteTypeArgs(parsed, typeArgs));
    }

    MethodHit makeMethodHit(const std::string& owner,
                            const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method,
                            const TypeArgMap& typeArgs)
    {
        MethodHit hit;
        hit.owner = owner;
        hit.typeArgs = typeArgs;
        if (!method) return hit;

        hit.name = method->getName();
        hit.access = method->getAccessModifier();
        hit.isStatic = method->isStatic();
        hit.method = method;
        hit.declaredReturn = method->getUnifiedReturnType();
        hit.typeParameters = typeParameterNames(method->getGenericTypeParameters());
        hit.returnType = substituteTypeName(
            displayOf(hit.declaredReturn, method->getReturnType()), typeArgs);

        const auto& params = method->getParametersWithTypes();
        std::size_t first = 0;
        // LSP-built definitions never carry `this`; engine-built ones
        // (compiler registrar, ObjectClassBootstrap) prepend it.
        if (!hit.isStatic && !params.empty() && params.front().first == "this") {
            first = 1;
        }
        for (std::size_t i = first; i < params.size(); ++i) {
            hit.params.emplace_back(params[i].first,
                                    substituteTypeName(params[i].second.toString(), typeArgs));
        }
        return hit;
    }

    MethodHit makeSignatureHit(const std::string& owner,
                               const runtimeTypes::klass::MethodSignature& signature,
                               const TypeArgMap& typeArgs)
    {
        MethodHit hit;
        hit.owner = owner;
        hit.name = signature.name;
        hit.typeArgs = typeArgs;
        hit.access = ast::AccessModifier::PUBLIC;
        hit.declaredReturn = signature.returnType;
        hit.typeParameters = typeParameterNames(signature.genericParameters);
        if (signature.returnType) {
            hit.returnType = substituteTypeName(signature.returnType->toString(), typeArgs);
        }
        for (const auto& [paramName, paramType] : signature.parameters) {
            const std::string display = paramType ? paramType->toString() : std::string("?");
            hit.params.emplace_back(paramName, substituteTypeName(display, typeArgs));
        }
        return hit;
    }

    FieldHit makeFieldHit(const std::string& owner,
                          const std::shared_ptr<runtimeTypes::klass::FieldDefinition>& field,
                          const TypeArgMap& typeArgs)
    {
        FieldHit hit;
        hit.owner = owner;
        hit.typeArgs = typeArgs;
        if (!field) return hit;

        hit.name = field->getName();
        hit.access = field->getAccessModifier();
        hit.isStatic = field->isStatic();
        hit.field = field;
        hit.type = substituteTypeName(displayOf(field->getUnifiedType(), field->getType()), typeArgs);
        return hit;
    }

    ::types::UnifiedTypePtr callResult(const MethodHit& hit, const std::vector<std::string>& typeArguments)
    {
        TypeArgMap bindings = bindTypeArguments(hit.typeParameters, typeArguments);
        bindings.insert(hit.typeArgs.begin(), hit.typeArgs.end());
        return substituteTypeArgs(hit.declaredReturn, bindings);
    }

    TypeArgMap bindTypeArguments(const std::vector<std::string>& typeParameters,
                                 const std::vector<std::string>& typeArguments)
    {
        TypeArgMap bindings;
        if (typeParameters.size() != typeArguments.size()) return bindings;
        for (std::size_t i = 0; i < typeParameters.size(); ++i) {
            bindings[typeParameters[i]] = typeArguments[i];
        }
        return bindings;
    }

    std::vector<std::string> typeParameterNames(const std::vector<ast::GenericTypeParameter>& parameters)
    {
        std::vector<std::string> names;
        names.reserve(parameters.size());
        for (const auto& parameter : parameters) names.push_back(parameter.name);
        return names;
    }

    std::string overrideKey(const MethodHit& hit)
    {
        // Whitespace-insensitive: a substituted `Map<String, Int>` and a
        // declared `Map<String,Int>` are the same parameter type.
        std::string key = hit.name + "(";
        for (std::size_t i = 0; i < hit.params.size(); ++i) {
            if (i > 0) key += ",";
            for (const char c : hit.params[i].second) {
                if (!std::isspace(static_cast<unsigned char>(c))) key += c;
            }
        }
        key += ")";
        return key;
    }
}

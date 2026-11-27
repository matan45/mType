#include "MemberHits.hpp"

#include "../../../mType/environment/registry/FieldDefinition.hpp"
#include "../../../mType/environment/registry/InterfaceDefinition.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"
#include "../../../mType/types/TypeSubstitutionService.hpp"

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
        const ::types::TypeSubstitutionService subst;
        return subst.resolveGenericType(type, typeArgs);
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

    std::string overrideKey(const MethodHit& hit)
    {
        std::string key = hit.name + "(";
        for (std::size_t i = 0; i < hit.params.size(); ++i) {
            if (i > 0) key += ",";
            key += hit.params[i].second;
        }
        key += ")";
        return key;
    }
}

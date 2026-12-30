#include "OverrideSignature.hpp"

#include <cstddef>
#include <vector>
#include "ClassDefinition.hpp"
#include "MethodDefinition.hpp"
#include "SignatureUtils.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeSubstitutionService.hpp"

namespace runtimeTypes::klass
{
    std::string OverrideSignature::of(const MethodDefinition& method, const Bindings& bindings)
    {
        return canonical(exact(method, bindings));
    }

    std::string OverrideSignature::exact(const MethodDefinition& method, const Bindings& bindings)
    {
        // The method's own parameters hide a class parameter of the same name.
        Bindings all = positions(method);
        all.insert(bindings.begin(), bindings.end());
        return ::types::TypeConversionUtils::canonicalTypeName(bind(declared(method), all));
    }

    std::shared_ptr<MethodDefinition> OverrideSignature::overriddenOf(
        const std::vector<std::shared_ptr<MethodDefinition>>& methods, const Bindings& bindings,
        const MethodDefinition& method, const Bindings& ownBindings)
    {
        std::shared_ptr<MethodDefinition> found;
        for (const auto& inherited : methods)
        {
            if (!inherited || !isInherited(*inherited) || !overrides(method, ownBindings, *inherited, bindings))
            {
                continue;
            }
            if (exact(method, ownBindings) == exact(*inherited, bindings)) return inherited;
            if (!found) found = inherited;
        }
        return found;
    }

    std::string OverrideSignature::declared(const MethodDefinition& method)
    {
        std::vector<std::string> types;
        for (const auto& [name, type] : method.getParameters())
        {
            if (name != "this")
            {
                types.push_back(::types::TypeConversionUtils::getTypeDisplayName(type));
            }
        }
        return SignatureUtils::generateTypeSignatureFromNames(types);
    }

    bool OverrideSignature::overrides(const MethodDefinition& method, const MethodDefinition& inherited,
                                      const Bindings& bindings)
    {
        return overrides(method, {}, inherited, bindings);
    }

    bool OverrideSignature::overrides(const MethodDefinition& method, const Bindings& ownBindings,
                                      const MethodDefinition& inherited, const Bindings& bindings)
    {
        // Own type parameters are matched by position; a method loaded from
        // old metadata has lost their names, so both are compared as spelled.
        const bool byPosition = method.hasKnownTypeParameterNames() && inherited.hasKnownTypeParameterNames();
        const auto signature = [byPosition](const MethodDefinition& declaration, const Bindings& bound) {
            return byPosition ? of(declaration, bound) : canonical(bind(declared(declaration), bound));
        };
        if (signature(method, ownBindings) == signature(inherited, bindings))
        {
            return true;
        }
        // MYT-499: the `?` of a clause (`extends Holder<Apple?>`) may be left
        // out. Any other difference in nullability is a different type.
        const auto withoutNull = [](Bindings bound) {
            for (auto& [parameter, type] : bound)
            {
                type = SignatureUtils::withoutNullability(type);
            }
            return bound;
        };
        return signature(method, withoutNull(ownBindings)) == signature(inherited, withoutNull(bindings));
    }

    bool OverrideSignature::isInherited(const MethodDefinition& method)
    {
        return method.isAbstract() || method.getAccessModifier() != ast::AccessModifier::PRIVATE;
    }

    std::string OverrideSignature::bind(const std::string& typeSignature, const Bindings& bindings)
    {
        if (bindings.empty() || typeSignature.empty())
        {
            return typeSignature;
        }
        const ::types::TypeSubstitutionService substitution;
        std::vector<std::string> parts = SignatureUtils::parseTypeSignature(typeSignature);
        for (auto& part : parts)
        {
            part = substitution.resolveGenericType(part, bindings);
        }
        return SignatureUtils::generateTypeSignatureFromNames(parts);
    }

    std::string OverrideSignature::canonical(const std::string& typeSignature)
    {
        using ::types::TypeConversionUtils;
        return TypeConversionUtils::eraseNullableArguments(TypeConversionUtils::canonicalTypeName(typeSignature));
    }

    std::string OverrideSignature::ignoringNullability(const std::string& typeSignature)
    {
        return SignatureUtils::withoutNullability(::types::TypeConversionUtils::canonicalTypeName(typeSignature));
    }

    OverrideSignature::Bindings OverrideSignature::positions(const MethodDefinition& method)
    {
        Bindings positions;
        const auto& parameters = method.getGenericTypeParameters();
        for (std::size_t i = 0; i < parameters.size(); ++i)
        {
            // Not an identifier, so no type can be named so.
            positions[parameters[i].name] = "#" + std::to_string(i);
        }
        return positions;
    }
}

#include "OverrideMatcher.hpp"

#include <algorithm>
#include <cstddef>
#include "../types/TypeValidator.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::registration
{
    using runtimeTypes::klass::OverrideSignature;
    using runtimeTypes::klass::SignatureUtils;
    using ::types::TypeConversionUtils;

    namespace
    {
        // Return type as declared, without its outer `?`.
        std::string declaredReturnType(const runtimeTypes::klass::MethodDefinition& method)
        {
            return method.getUnifiedReturnType()
                ? TypeConversionUtils::stripNullable(method.getUnifiedReturnType()->toString())
                : TypeConversionUtils::getTypeDisplayName(method.getReturnType());
        }

        // Parameter count without the implicit `this`.
        size_t arityOf(const runtimeTypes::klass::MethodDefinition& method)
        {
            const size_t count = method.getParameters().size();
            return !method.isStatic() && count > 0 ? count - 1 : count;
        }

        bool isPromise(const std::string& type)
        {
            return type.rfind("Promise<", 0) == 0 && type.back() == '>';
        }

        std::string promisedType(const std::string& promise)
        {
            const size_t open = promise.find('<');
            return promise.substr(open + 1, promise.size() - open - 2);
        }
    }

    OverrideMatcher::OverrideMatcher(std::shared_ptr<environment::Environment> environment, ClassDefPtr childClass)
        : environment(std::move(environment)), childClass(std::move(childClass))
    {
        const auto levels = this->childClass->ancestorTypeBindings();
        const auto chain = this->childClass->getInheritanceChain();
        for (size_t i = 0; i < chain.size() && i < levels.size(); ++i)
        {
            ancestors.emplace_back(chain[i], levels[i]);
        }
    }

    std::optional<OverrideMatcher::Inherited> OverrideMatcher::findOverridden(const MethodDefPtr& childMethod) const
    {
        for (const auto& [owner, bindings] : ancestors)
        {
            for (const auto& method : owner->getAllInstanceMethodOverloads(childMethod->getName()))
            {
                Inherited inherited{method, owner, bindings};
                if (method && overrides(childMethod, inherited)) return inherited;
            }
        }
        return std::nullopt;
    }

    std::optional<OverrideMatcher::Inherited> OverrideMatcher::findNotOverridden(const MethodDefPtr& childMethod) const
    {
        for (const auto& [owner, bindings] : ancestors)
        {
            for (const auto& method : owner->getAllInstanceMethodOverloads(childMethod->getName()))
            {
                if (!method || method->getParameters().size() != childMethod->getParameters().size()) continue;
                Inherited inherited{method, owner, bindings};
                if (!overriddenByAny(inherited)) return inherited;
            }
        }
        return std::nullopt;
    }

    std::optional<OverrideMatcher::Inherited> OverrideMatcher::findStaticConflict(const MethodDefPtr& childMethod) const
    {
        for (const auto& [owner, bindings] : ancestors)
        {
            const auto& name = childMethod->getName();
            for (const auto& method : childMethod->isStatic() ? owner->getAllInstanceMethodOverloads(name)
                                                              : owner->getAllStaticMethodOverloads(name))
            {
                if (!method || method->getAccessModifier() == ast::AccessModifier::PRIVATE) continue;
                Inherited inherited{method, owner, bindings};
                if (overrides(childMethod, inherited)) return inherited;
            }
        }
        return std::nullopt;
    }

    bool OverrideMatcher::overriddenByAny(const Inherited& inherited) const
    {
        const auto overloads = childClass->getAllInstanceMethodOverloads(inherited.method->getName());
        return std::any_of(overloads.begin(), overloads.end(),
                           [&](const auto& method) { return method && overrides(method, inherited); });
    }

    bool OverrideMatcher::overrides(const MethodDefPtr& childMethod, const Inherited& inherited)
    {
        if (arityOf(*childMethod) != arityOf(*inherited.method))
        {
            return false;
        }
        const std::string declared = inherited.method->getTypeSignature();
        // Own type parameters are matched by position; a method loaded from
        // old metadata has lost their names, so both are compared as spelled.
        const bool byPosition =
            childMethod->hasKnownTypeParameterNames() && inherited.method->hasKnownTypeParameterNames();
        const std::string child = byPosition ? OverrideSignature::of(*childMethod)
                                             : OverrideSignature::canonical(childMethod->getTypeSignature());
        const auto matches = [&](const Bindings& bindings) {
            return child == (byPosition ? OverrideSignature::of(*inherited.method, bindings)
                                        : OverrideSignature::canonical(OverrideSignature::bind(declared, bindings)));
        };
        if (matches(inherited.bindings))
        {
            return true;
        }
        // MYT-499: the `?` of a clause (`extends Holder<Apple?>`) may be left
        // out. Any other difference in nullability is a different type.
        Bindings withoutNull = inherited.bindings;
        for (auto& [parameter, type] : withoutNull)
        {
            type = SignatureUtils::withoutNullability(type);
        }
        return matches(withoutNull);
    }

    bool OverrideMatcher::returnTypeFits(const MethodDefPtr& childMethod, const Inherited& inherited) const
    {
        Bindings parentBindings = inherited.bindings;
        Bindings childBindings;
        if (childMethod->hasKnownTypeParameterNames() && inherited.method->hasKnownTypeParameterNames())
        {
            childBindings = OverrideSignature::positions(*childMethod);
            for (auto& [parameter, position] : OverrideSignature::positions(*inherited.method))
            {
                parentBindings[parameter] = position;
            }
        }
        const ::types::TypeSubstitutionService substitution;
        const std::string expected = OverrideSignature::canonical(
            substitution.resolveGenericType(declaredReturnType(*inherited.method), parentBindings));
        const std::string actual = OverrideSignature::canonical(
            substitution.resolveGenericType(declaredReturnType(*childMethod), childBindings));

        const bool mayReturnNull = childMethod->isReturnNullable();
        const bool nullExpected =
            inherited.method->isReturnNullable() || TypeConversionUtils::isNullableType(expected);
        if (mayReturnNull && !nullExpected)
        {
            return false;
        }
        const std::string expectedType = TypeConversionUtils::stripNullable(expected);
        return expectedType == actual ||
            (childMethod->getReturnType() == inherited.method->getReturnType() &&
             returnTypeAssignable(expectedType, actual));
    }

    bool OverrideMatcher::returnTypeAssignable(const std::string& expected, const std::string& actual) const
    {
        if (expected == actual)
        {
            return true;
        }
        if (isPromise(expected) || isPromise(actual))
        {
            return isPromise(expected) && isPromise(actual) &&
                returnTypeAssignable(promisedType(expected), promisedType(actual));
        }
        // A type parameter of the class or method is judged by its name only;
        // whether its bound fits is not known here.
        const std::string base = actual.substr(0, actual.find('<'));
        const bool named = environment->findClass(base) || environment->findInterface(base);
        if (!named && !TypeConversionUtils::hasArraySuffix(actual))
        {
            return true;
        }
        using Assignability = types::TypeValidator::ObjectAssignability;
        return types::TypeValidator(environment).classifyObjectAssignment(expected, actual) == Assignability::Ok;
    }

    std::string OverrideMatcher::returnTypeShown(const MethodDefPtr& method, const Bindings& bindings)
    {
        const std::string type =
            ::types::TypeSubstitutionService().resolveGenericType(declaredReturnType(*method), bindings);
        return method->isReturnNullable() && !TypeConversionUtils::isNullableType(type) ? type + "?" : type;
    }
}

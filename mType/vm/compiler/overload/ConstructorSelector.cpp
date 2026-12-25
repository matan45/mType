#include "ConstructorSelector.hpp"
#include "AccessibleOverloads.hpp"
#include <algorithm>
#include <cstdint>
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include "../visitors/GenericScopeHelper.hpp"
#include "../../../errors/AmbiguousCallException.hpp"
#include "../../../errors/NoMatchingOverloadException.hpp"

namespace vm::compiler::overload
{
    ConstructorSelector::ConstructorSelector(visitors::CompilerContext& context,
                                             visitors::ParameterValidator& validator)
        : ctx(context), validator(validator)
    {
    }

    const ConstructorSelector::Constructor* ConstructorSelector::select(
        const runtimeTypes::klass::ClassDefinition& classDef, const Arguments& arguments,
        const Bindings& bindings, const TypeParameterNames& typeParameters,
        const ast::SourceLocation& location) const
    {
        const auto usable = usableFor(classDef, arguments, bindings, typeParameters, location);
        const auto* selected = usable.size() < 2 ? (usable.empty() ? nullptr : usable.front())
            : choose(classDef.getName(), usable, arguments, bindings, typeParameters, location);
        if (selected && classDef.getConstructors().size() > 1)
        {
            // The check also notes which arguments may be null (ElementRead):
            // that has to be what the constructor that runs says.
            validator.validateConstructorParameters(arguments, selected, location, bindings, &typeParameters);
        }
        return selected;
    }

    const ConstructorSelector::Constructor* ConstructorSelector::choose(
        const std::string& className, const std::vector<const Constructor*>& usable, const Arguments& arguments,
        const Bindings& bindings, const TypeParameterNames& typeParameters,
        const ast::SourceLocation& location) const
    {
        const auto best = bestOf(usable, arguments, bindings, typeParameters);
        if (best.empty())
        {
            throw errors::NoMatchingOverloadException(className, signatures(usable), argumentNames(arguments), location);
        }
        // A tie over an argument of unknown type is not an ambiguity the
        // caller could resolve: the first declared runs, as before.
        if (best.size() < 2 || !best.front().complete)
        {
            return best.front().constructor;
        }
        std::vector<const Constructor*> tied;
        for (const auto& ranked : best)
        {
            tied.push_back(ranked.constructor);
        }
        throw errors::AmbiguousCallException(className, signatures(tied), argumentNames(arguments), location);
    }

    std::vector<const ConstructorSelector::Constructor*> ConstructorSelector::usableFor(
        const runtimeTypes::klass::ClassDefinition& classDef, const Arguments& arguments, const Bindings& bindings,
        const TypeParameterNames& typeParameters, const ast::SourceLocation& location) const
    {
        const std::string caller = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
        const AccessibleOverloads access(*ctx.env, caller);
        std::vector<const Constructor*> candidates;
        std::vector<const Constructor*> accessible;
        for (const auto& constructor : classDef.getConstructors())
        {
            if (constructor->getParameterCount() != arguments.size())
            {
                continue;
            }
            candidates.push_back(constructor.get());
            if (access.allows(constructor->getAccessModifier(), classDef.getName()))
            {
                accessible.push_back(constructor.get());
            }
        }

        std::exception_ptr mismatch;
        auto usable = accepting(accessible, arguments, bindings, typeParameters, location, mismatch);
        if (usable.empty() && accessible.size() < candidates.size())
        {
            std::exception_ptr ofOthers;
            usable = accepting(candidates, arguments, bindings, typeParameters, location, ofOthers);
            mismatch = mismatch ? mismatch : ofOthers;
        }
        if (usable.empty() && !candidates.empty())
        {
            refuse(accessible.empty() ? candidates : accessible, classDef.getName(), arguments, bindings,
                   typeParameters, location, mismatch);
        }
        return usable;
    }

    std::vector<const ConstructorSelector::Constructor*> ConstructorSelector::accepting(
        const std::vector<const Constructor*>& candidates, const Arguments& arguments, const Bindings& bindings,
        const TypeParameterNames& typeParameters, const ast::SourceLocation& location,
        std::exception_ptr& mismatch) const
    {
        std::vector<const Constructor*> usable;
        for (const auto* constructor : candidates)
        {
            try
            {
                validator.validateConstructorParameters(arguments, constructor, location, bindings, &typeParameters);
                usable.push_back(constructor);
            }
            catch (const errors::TypeException&)
            {
                mismatch = std::current_exception();
            }
        }
        return usable;
    }

    void ConstructorSelector::refuse(const std::vector<const Constructor*>& constructors, const std::string& className,
                                     const Arguments& arguments, const Bindings& bindings,
                                     const TypeParameterNames& typeParameters, const ast::SourceLocation& location,
                                     const std::exception_ptr& mismatch) const
    {
        if (constructors.size() == 1)
        {
            std::rethrow_exception(mismatch);  // names the parameter and both types
        }
        const auto nullArgument = OverloadResolver::refusedNull(
            ctx.typeInference.inferArgumentParameterTypes(arguments), [&](const auto& argumentTypes) {
                return std::any_of(constructors.begin(), constructors.end(), [&](const Constructor* constructor) {
                    return rank(*constructor, argumentTypes, bindings, typeParameters).complete;
                });
            });
        if (nullArgument)
        {
            throw errors::NoMatchingOverloadException(className, signatures(constructors), argumentNames(arguments),
                                                      *nullArgument, location);
        }
        throw errors::NoMatchingOverloadException(className, signatures(constructors), argumentNames(arguments),
                                                  location);
    }

    std::vector<ConstructorSelector::Ranked> ConstructorSelector::bestOf(
        const std::vector<const Constructor*>& usable, const Arguments& arguments, const Bindings& bindings,
        const TypeParameterNames& typeParameters) const
    {
        const auto argumentTypes = ctx.typeInference.inferArgumentParameterTypes(arguments);
        std::vector<Ranked> best;
        for (const auto* constructor : usable)
        {
            auto ranked = rank(*constructor, argumentTypes, bindings, typeParameters);
            if (!ranked.takesLambdas)
            {
                continue;
            }
            if (best.empty() || ranked.match.isBetterThan(best.front().match))
            {
                best.assign(1, std::move(ranked));
            }
            else if (!best.front().match.isBetterThan(ranked.match))
            {
                best.push_back(std::move(ranked));
            }
        }
        return best;
    }

    ConstructorSelector::Ranked ConstructorSelector::rank(const Constructor& constructor,
                                                          const std::vector<value::ParameterType>& argumentTypes,
                                                          const Bindings& bindings,
                                                          const TypeParameterNames& typeParameters) const
    {
        const auto mayBeNull = [this](const std::string& name) {
            return visitors::typeParamInScopeMayBeNullable(ctx, name);
        };
        Ranked ranked{&constructor, {}, true, true};
        for (size_t i = 0; i < argumentTypes.size(); ++i)
        {
            const auto parameter =
                OverloadResolver::boundParameter(constructor.getParametersWithTypes()[i].second, bindings, mayBeNull);
            auto conversion = OverloadResolver::analyzeParameterConversion(
                argumentTypes[i], parameter, *ctx.env, &typeParameters);
            if (!conversion.isValid())
            {
                // The checks above accepted it, so it only ranks last; but
                // they accept a lambda for any type (MYT-744).
                conversion = ParameterConversion(ConversionType::GENERIC_PARAMETER, 0);
                ranked.complete = false;
                ranked.takesLambdas = ranked.takesLambdas && !argumentTypes[i].lambdaParameterCount;
            }
            ranked.match.conversions.push_back(conversion);
        }
        ranked.match.calculateScore();
        return ranked;
    }

    std::vector<std::string> ConstructorSelector::argumentNames(const Arguments& arguments) const
    {
        std::vector<std::string> names;
        for (const auto& type : ctx.typeInference.inferArgumentParameterTypes(arguments))
        {
            names.push_back(runtimeTypes::klass::SignatureUtils::getTypeName(type));
        }
        return names;
    }

    std::vector<std::string> ConstructorSelector::signatures(const std::vector<const Constructor*>& constructors)
    {
        std::vector<std::string> names;
        for (const auto* constructor : constructors)
        {
            names.push_back(constructor->getTypeSignature());
        }
        return names;
    }

    void ConstructorSelector::appendSignature(visitors::CompilerContext& context, std::vector<uint64_t>& operands,
                                              const runtimeTypes::klass::ClassDefinition& classDef,
                                              const Constructor* constructor)
    {
        if (constructor && classDef.countConstructors(constructor->getParameterCount()) > 1)
        {
            operands.push_back(context.program.getConstantPool().addString(constructor->getTypeSignature()));
        }
    }
}

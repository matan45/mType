#include "ConstructorSelector.hpp"
#include <cstdint>
#include <exception>
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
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
        std::vector<const Constructor*> candidates;
        for (const auto& constructor : classDef.getConstructors())
        {
            if (constructor->getParameterCount() == arguments.size())
            {
                candidates.push_back(constructor.get());
            }
        }
        const auto usable = accepting(candidates, classDef.getName(), arguments, bindings, typeParameters, location);
        const auto* selected = usable.size() < 2 ? (usable.empty() ? nullptr : usable.front())
            : choose(classDef.getName(), usable, arguments, bindings, typeParameters, location);
        if (selected && candidates.size() > 1)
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

    std::vector<const ConstructorSelector::Constructor*> ConstructorSelector::accepting(
        const std::vector<const Constructor*>& candidates, const std::string& className,
        const Arguments& arguments, const Bindings& bindings, const TypeParameterNames& typeParameters,
        const ast::SourceLocation& location) const
    {
        std::vector<const Constructor*> usable;
        std::exception_ptr mismatch;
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
        if (usable.empty() && candidates.size() > 1)
        {
            throw errors::NoMatchingOverloadException(className, signatures(candidates), argumentNames(arguments),
                                                      location);
        }
        if (usable.empty() && mismatch)
        {
            std::rethrow_exception(mismatch);  // names the parameter and both types
        }
        return usable;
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
        Ranked ranked{&constructor, {}, true, true};
        for (size_t i = 0; i < argumentTypes.size(); ++i)
        {
            const auto parameter =
                OverloadResolver::boundParameter(constructor.getParametersWithTypes()[i].second, bindings);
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

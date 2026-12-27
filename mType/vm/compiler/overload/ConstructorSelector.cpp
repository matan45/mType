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
    namespace
    {
        // Of choices, or of ranked ones.
        template <typename Entries>
        std::vector<const ConstructorSelector::Constructor*> constructorsOf(const Entries& entries)
        {
            std::vector<const ConstructorSelector::Constructor*> constructors;
            for (const auto& entry : entries)
            {
                constructors.push_back(entry.constructor);
            }
            return constructors;
        }
    }

    ConstructorSelector::ConstructorSelector(visitors::CompilerContext& context,
                                             visitors::ParameterValidator& validator)
        : ctx(context), validator(validator)
    {
    }

    ConstructorSelector::Choice ConstructorSelector::select(
        const runtimeTypes::klass::ClassDefinition& classDef, const Arguments& arguments, const Bindings& bindings,
        const ast::SourceLocation& location, const FindTypeArguments& findTypeArguments) const
    {
        const Call call{classDef, arguments, bindings, location, findTypeArguments};
        const auto usable = usableFor(call);
        if (usable.empty())
        {
            return {nullptr, bindings};
        }
        auto selected = usable.size() < 2 ? usable.front() : choose(usable, call);
        if (classDef.getConstructors().size() > 1)
        {
            // The check also notes which arguments may be null (ElementRead):
            // that has to be what the constructor that runs says.
            const auto open = openTypeParameters(call, selected.bindings);
            validator.validateConstructorParameters(arguments, selected.constructor, location, selected.bindings, &open);
        }
        return selected;
    }

    ConstructorSelector::Choice ConstructorSelector::choose(const std::vector<Choice>& usable, const Call& call) const
    {
        const std::string& className = call.classDef.getName();
        const auto argumentTypes = ctx.typeInference.inferArgumentParameterTypes(call.arguments);
        auto best = bestOf(usable, argumentTypes, call);
        if (best.size() > 1 && call.findTypeArguments)
        {
            // `K(T)` and `K(Dog)` take a Dog equally well with T as Dog: the second one names it.
            const auto open = openTypeParameters(call, call.bindings);
            best = ranking(call.bindings, open).bestOf(constructorsOf(best), argumentTypes);
        }
        if (best.empty())
        {
            throw errors::NoMatchingOverloadException(className, signatures(constructorsOf(usable)),
                                                      argumentNames(call.arguments), call.location);
        }
        // A tie over an argument of unknown type is not an ambiguity the
        // caller could resolve: the first declared runs, as before.
        if (best.size() < 2 || !best.front().complete)
        {
            return *std::find_if(usable.begin(), usable.end(), [&best](const Choice& choice) {
                return choice.constructor == best.front().constructor;
            });
        }
        throw errors::AmbiguousCallException(className, signatures(constructorsOf(best)),
                                             argumentNames(call.arguments), call.location);
    }

    std::vector<ConstructorRanking::Ranked> ConstructorSelector::bestOf(
        const std::vector<Choice>& usable, const std::vector<value::ParameterType>& argumentTypes, const Call& call) const
    {
        std::vector<ConstructorRanking::Ranked> ranked;
        for (const auto& [constructor, bindings] : usable)
        {
            for (auto& alone : ranking(bindings, openTypeParameters(call, bindings)).bestOf({constructor}, argumentTypes))
            {
                ranked.push_back(std::move(alone));
            }
        }
        return CandidateMatch::unbeaten(
            ranked, [](const ConstructorRanking::Ranked& one) -> const CandidateMatch& { return one.match; });
    }

    std::vector<ConstructorSelector::Choice> ConstructorSelector::usableFor(const Call& call) const
    {
        const std::string caller = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
        const auto candidates = ConstructorRanking::withParameterCount(call.classDef, call.arguments.size());
        const auto accessible = AccessibleOverloads(*ctx.env, caller).among(candidates, call.classDef.getName());

        Refusal refusal;
        auto usable = accepting(accessible, call, refusal);
        if (usable.empty() && accessible.size() < candidates.size())
        {
            Refusal ofOthers;
            usable = accepting(candidates, call, ofOthers);
            refusal = refusal.mismatch ? refusal : ofOthers;
        }
        if (usable.empty() && !candidates.empty())
        {
            refuse(accessible.empty() ? candidates : accessible, call, refusal);
        }
        return usable;
    }

    std::vector<ConstructorSelector::Choice> ConstructorSelector::accepting(
        const std::vector<const Constructor*>& candidates, const Call& call, Refusal& refusal) const
    {
        std::vector<Choice> usable;
        for (const auto* constructor : candidates)
        {
            try
            {
                auto bindings = typeArgumentsFor(*constructor, call, refusal);
                const auto open = openTypeParameters(call, bindings);
                validator.validateConstructorParameters(call.arguments, constructor, call.location, bindings, &open);
                usable.push_back({constructor, std::move(bindings)});
            }
            catch (const errors::TypeException&)
            {
                refusal.mismatch = std::current_exception();
            }
        }
        return usable;
    }

    ConstructorSelector::Bindings ConstructorSelector::typeArgumentsFor(const Constructor& constructor, const Call& call,
                                                                        Refusal& refusal) const
    {
        if (!call.findTypeArguments)
        {
            return call.bindings;
        }
        try
        {
            return call.findTypeArguments(constructor);
        }
        catch (const errors::TypeException& refused)
        {
            auto& said = refusal.typeArguments;
            if (std::find(said.begin(), said.end(), refused.getMessage()) == said.end())
            {
                said.push_back(refused.getMessage());
            }
            throw;
        }
    }

    ConstructorSelector::TypeParameterNames ConstructorSelector::openTypeParameters(const Call& call,
                                                                                    const Bindings& bindings) const
    {
        return visitors::openTypeParameters(
            visitors::calleeTypeParameters(ctx, {}, false, call.classDef.getName()), bindings);
    }

    void ConstructorSelector::refuse(const std::vector<const Constructor*>& constructors, const Call& call,
                                     const Refusal& refusal) const
    {
        if (constructors.size() == 1)
        {
            std::rethrow_exception(refusal.mismatch);  // names the parameter and both types
        }
        const std::string& className = call.classDef.getName();
        const auto open = openTypeParameters(call, call.bindings);
        const auto nullArgument = OverloadResolver::refusedNull(
            ctx.typeInference.inferArgumentParameterTypes(call.arguments), [&](const auto& argumentTypes) {
                return ranking(call.bindings, open).anyTakes(constructors, argumentTypes);
            });
        if (nullArgument)
        {
            throw errors::NoMatchingOverloadException(className, signatures(constructors),
                                                      argumentNames(call.arguments), *nullArgument, call.location);
        }
        throw errors::NoMatchingOverloadException(className, signatures(constructors), argumentNames(call.arguments),
                                                  refusal.typeArguments, call.location);
    }

    ConstructorRanking ConstructorSelector::ranking(const Bindings& bindings,
                                                    const TypeParameterNames& typeParameters) const
    {
        return {*ctx.env, bindings, typeParameters, [this](const std::string& name) {
                    return visitors::typeParamInScopeMayBeNullable(ctx, name);
                }};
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
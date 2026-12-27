#include "ConstructorSelector.hpp"
#include "AccessibleOverloads.hpp"
#include "CandidateBounds.hpp"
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
        const Call call{classDef, arguments, bindings, typeParameters, location};
        const auto usable = usableFor(call);
        const auto* selected =
            usable.size() < 2 ? (usable.empty() ? nullptr : usable.front()) : choose(usable, call);
        if (selected && classDef.getConstructors().size() > 1)
        {
            // The check also notes which arguments may be null (ElementRead):
            // that has to be what the constructor that runs says.
            validator.validateConstructorParameters(arguments, selected, location, bindings, &typeParameters);
        }
        return selected;
    }

    const ConstructorSelector::Constructor* ConstructorSelector::choose(
        const std::vector<const Constructor*>& usable, const Call& call) const
    {
        const std::string& className = call.classDef.getName();
        const auto best = ranking(call).bestOf(usable, ctx.typeInference.inferArgumentParameterTypes(call.arguments));
        if (best.empty())
        {
            throw errors::NoMatchingOverloadException(className, signatures(usable), argumentNames(call.arguments),
                                                      call.location);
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
        throw errors::AmbiguousCallException(className, signatures(tied), argumentNames(call.arguments), call.location);
    }

    std::vector<const ConstructorSelector::Constructor*> ConstructorSelector::usableFor(const Call& call) const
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

    std::vector<const ConstructorSelector::Constructor*> ConstructorSelector::accepting(
        const std::vector<const Constructor*>& candidates, const Call& call, Refusal& refusal) const
    {
        std::vector<const Constructor*> usable;
        for (const auto* constructor : candidates)
        {
            try
            {
                validator.validateConstructorParameters(call.arguments, constructor, call.location, call.bindings,
                                                        &call.typeParameters);
                // The only one runs as before: what `new K<>(x)` is of, its target says.
                const auto broken = candidates.size() > 1 ? brokenBound(*constructor, call) : std::nullopt;
                if (broken)
                {
                    refusal.brokenBounds.push_back(*broken);
                    throw errors::TypeException(*broken, call.location);
                }
                usable.push_back(constructor);
            }
            catch (const errors::TypeException&)
            {
                refusal.mismatch = std::current_exception();
            }
        }
        return usable;
    }

    std::optional<std::string> ConstructorSelector::brokenBound(const Constructor& constructor, const Call& call) const
    {
        auto open = call.classDef.getGenericParameters();
        std::erase_if(open, [&](const auto& parameter) { return !call.typeParameters.contains(parameter.name); });
        if (!CandidateBounds::hasBounds(open))
        {
            return std::nullopt;
        }
        const std::string name = "'" + call.classDef.getName() + "(" + constructor.getTypeSignature() + ")'";
        return CandidateBounds(*ctx.env, ctx.typeValidator)
            .violationOfAny({name, open, call.bindings, constructor.getParametersWithTypes()},
                            ctx.typeInference.inferArgumentParameterTypes(call.arguments));
    }

    void ConstructorSelector::refuse(const std::vector<const Constructor*>& constructors, const Call& call,
                                     const Refusal& refusal) const
    {
        if (constructors.size() == 1)
        {
            std::rethrow_exception(refusal.mismatch);  // names the parameter and both types
        }
        const std::string& className = call.classDef.getName();
        const auto nullArgument = OverloadResolver::refusedNull(
            ctx.typeInference.inferArgumentParameterTypes(call.arguments), [&](const auto& argumentTypes) {
                return ranking(call).anyTakes(constructors, argumentTypes);
            });
        if (nullArgument)
        {
            throw errors::NoMatchingOverloadException(className, signatures(constructors),
                                                      argumentNames(call.arguments), *nullArgument, call.location);
        }
        throw errors::NoMatchingOverloadException(className, signatures(constructors), argumentNames(call.arguments),
                                                  refusal.brokenBounds, call.location);
    }

    ConstructorRanking ConstructorSelector::ranking(const Call& call) const
    {
        return {*ctx.env, call.bindings, call.typeParameters, [this](const std::string& name) {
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
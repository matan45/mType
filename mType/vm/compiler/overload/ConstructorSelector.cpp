#include "ConstructorSelector.hpp"
#include "AccessibleOverloads.hpp"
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
        const auto best = ranking(bindings, typeParameters)
                              .bestOf(usable, ctx.typeInference.inferArgumentParameterTypes(arguments));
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
        const auto candidates = ConstructorRanking::withParameterCount(classDef, arguments.size());
        const auto accessible = AccessibleOverloads(*ctx.env, caller).among(candidates, classDef.getName());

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
                return ranking(bindings, typeParameters).anyTakes(constructors, argumentTypes);
            });
        if (nullArgument)
        {
            throw errors::NoMatchingOverloadException(className, signatures(constructors), argumentNames(arguments),
                                                      *nullArgument, location);
        }
        throw errors::NoMatchingOverloadException(className, signatures(constructors), argumentNames(arguments),
                                                  location);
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
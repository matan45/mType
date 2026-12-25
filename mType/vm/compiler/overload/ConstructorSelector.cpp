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
        const auto candidates = ConstructorRanking::withParameterCount(classDef, arguments.size());
        const auto usable = accepting(candidates, classDef.getName(), arguments, bindings, typeParameters, location);
        if (usable.size() < 2)
        {
            return usable.empty() ? nullptr : usable.front();
        }

        const auto best = ConstructorRanking(*ctx.env, bindings, typeParameters)
                              .bestOf(usable, ctx.typeInference.inferArgumentParameterTypes(arguments));
        if (best.empty())
        {
            throw errors::NoMatchingOverloadException(classDef.getName(), signatures(usable), argumentNames(arguments),
                                                      location);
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
        throw errors::AmbiguousCallException(classDef.getName(), signatures(tied), argumentNames(arguments), location);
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

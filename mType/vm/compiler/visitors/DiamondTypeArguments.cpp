#include "DiamondTypeArguments.hpp"
#include "CallTypeArguments.hpp"
#include "GenericScopeHelper.hpp"
#include "../registration/TypeParameterFacts.hpp"
#include "../types/GenericBoundChecker.hpp"
#include "../types/TypeArgumentInference.hpp"
#include "../types/TypeParameterRename.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include <utility>

namespace vm::compiler::visitors
{
    DiamondTypeArguments::DiamondTypeArguments(const CompilerContext& context,
                                               const runtimeTypes::klass::ClassDefinition& classDef,
                                               const ast::nodes::classes::NewNode& created)
        : ctx(context)
        , classDef(classDef)
        , created(created)
    {
    }

    DiamondTypeArguments::Bindings DiamondTypeArguments::with(const Constructor* constructor) const
    {
        const std::string& className = classDef.getName();
        const overload::DiamondCallee callee(*ctx.env, classDef, constructor);
        const Function& function = callee.asFunction();
        CallTypeArguments::Call call{"constructor", "new " + className, created.getArguments(), created.getLocation()};
        call.mayBeUnknown = true;
        // Among several, why this one is none is said by its own name.
        const bool isOneOfSeveral = constructor && classDef.countConstructors(created.getArgumentCount()) > 1;
        const std::string signature =
            isOneOfSeveral ? "'" + className + "(" + constructor->getTypeSignature() + ")'" : "";
        Bindings inferred;
        try
        {
            inferred = CallTypeArguments::infer(ctx, call, function);
        }
        catch (const errors::TypeException&)
        {
            if (isOneOfSeveral)
            {
                requireBoundsOfArguments(signature, function);
            }
            throw;
        }
        requireBounds(isOneOfSeveral ? signature : "'" + callee.typeOf(callee.typeArguments(inferred)) + "'", function,
                      inferred);
        takeObjectsOfLiterals(function, inferred);
        return callee.typeArguments(inferred);
    }

    void DiamondTypeArguments::requireBoundsOfArguments(const std::string& owner, const Function& callee) const
    {
        const auto types = ctx.typeInference.argumentTypeNames(created.getArguments(), callee, true);
        requireBounds(owner, callee,
                      ctx.typeInference.typeArgumentsSaid(created.getArguments(), callee, types, created.getLocation()));
    }

    void DiamondTypeArguments::takeObjectsOfLiterals(const Function& callee, Bindings& inferred) const
    {
        const auto open = types::TypeArgumentInference::openIn(callee, inferred);
        if (open.empty())
        {
            return;
        }
        Bindings said;
        try
        {
            const auto types = ctx.typeInference.argumentTypeNames(created.getArguments(), callee);
            said = types::TypeArgumentInference(*ctx.env, ctx.typeValidator)
                       .fromArguments(callee, types, created.getLocation());
        }
        catch (const errors::TypeException&)
        {
            return;  // `new Pair<>(5, "s")`: no type is both.
        }
        for (const std::string& typeParameter : open)
        {
            const auto type = said.find(typeParameter);
            auto withType = inferred;
            if (type != said.end() && ::types::TypeConversionUtils::stripNullable(type->second) == "Object" &&
                withType.emplace(*type).second && !brokenBound("", callee, withType))
            {
                inferred = std::move(withType);
            }
        }
    }

    std::string DiamondTypeArguments::typeOf(const Bindings& typeArguments) const
    {
        return overload::DiamondCallee(*ctx.env, classDef, nullptr).typeOf(typeArguments);
    }

    std::optional<std::string> DiamondTypeArguments::brokenBound(const std::string& owner, const Function& callee,
                                                                 const Bindings& inferred) const
    {
        const auto violation = types::GenericBoundChecker(*ctx.env).checkCall(
            owner, registration::recordedTypeParameters(callee.genericTypeParameters, callee.genericTypeParameterBounds),
            inferred, typeParametersInScope(ctx));
        return violation ? std::make_optional(types::TypeParameterRename::undo(violation->message)) : std::nullopt;
    }

    void DiamondTypeArguments::requireBounds(const std::string& owner, const Function& callee,
                                             const Bindings& inferred) const
    {
        if (const auto broken = brokenBound(owner, callee, inferred))
        {
            throw errors::TypeException(*broken, created.getLocation());
        }
    }
}

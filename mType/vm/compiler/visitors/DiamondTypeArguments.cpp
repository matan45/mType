#include "DiamondTypeArguments.hpp"
#include "CallTypeArguments.hpp"
#include "GenericScopeHelper.hpp"
#include "../registration/TypeParameterFacts.hpp"
#include "../types/GenericBoundChecker.hpp"
#include "../types/TypeArgumentInference.hpp"
#include "../types/TypeParameterRename.hpp"
#include "../../../errors/TypeException.hpp"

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
        if (constructor && classDef.countConstructors(created.getArgumentCount()) > 1)
        {
            // Among several, why this one is none is said by its own name.
            const auto types = ctx.typeInference.argumentTypeNames(call.arguments, function, call.mayBeUnknown);
            requireBounds("'" + className + "(" + constructor->getTypeSignature() + ")'", function,
                          types::TypeArgumentInference(*ctx.env, ctx.typeValidator)
                              .fromArguments(function, types, call.location));
        }
        const auto inferred = CallTypeArguments::infer(ctx, call, function);
        auto typeArguments = callee.typeArguments(inferred);
        requireBounds("'" + callee.typeOf(typeArguments) + "'", function, inferred);
        return typeArguments;
    }

    std::string DiamondTypeArguments::typeOf(const Bindings& typeArguments) const
    {
        return overload::DiamondCallee(*ctx.env, classDef, nullptr).typeOf(typeArguments);
    }

    void DiamondTypeArguments::requireBounds(const std::string& owner, const Function& callee,
                                             const Bindings& inferred) const
    {
        const auto violation = types::GenericBoundChecker(*ctx.env).checkCall(
            owner, registration::recordedTypeParameters(callee.genericTypeParameters, callee.genericTypeParameterBounds),
            inferred, typeParametersInScope(ctx));
        if (violation)
        {
            throw errors::TypeException(types::TypeParameterRename::undo(violation->message), created.getLocation());
        }
    }
}

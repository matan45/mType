#include "CallTypeArguments.hpp"
#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>
#include "GenericScopeHelper.hpp"
#include "../registration/TypeParameterFacts.hpp"
#include "../types/GenericBoundChecker.hpp"
#include "../types/NullableSpelling.hpp"
#include "../types/TypeParameterRename.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        bool contains(const std::vector<std::string>& names, const std::string& name)
        {
            return std::find(names.begin(), names.end(), name) != names.end();
        }

        // What the call gives where it stands: under an `await`, what its promise holds.
        std::string resultOf(const CompilerContext& ctx, const std::string& returnType, bool isAwaited)
        {
            if (!isAwaited || !::types::BuiltinPromise::isNamedBy(returnType, ctx.env.get()))
            {
                return returnType;
            }
            const auto held = ::types::TypeSubstitutionService().extractTypeArguments(
                ::types::TypeConversionUtils::stripNullable(returnType));
            return held.size() == 1 ? held.front() : returnType;
        }

        // Binds what is open to what the place of the call expects, and returns
        // what that says of each type parameter.
        CallTypeArguments::Bindings applyExpected(const CompilerContext& ctx,
                                                  const types::TypeArgumentInference& inference,
                                                  const CallTypeArguments::Call& call,
                                                  const CallTypeArguments::FunctionMetadata& callee,
                                                  CallTypeArguments::Bindings& bindings)
        {
            const auto expected = ctx.getCurrentExpectedTypeContext();
            const bool isReference = expected.expectedType == value::ValueType::OBJECT ||
                expected.expectedType == value::ValueType::ARRAY;
            if (!expected.isActive || !isReference || expected.expectedClassName.empty() || callee.returnType.empty())
            {
                return {};
            }
            const std::string returnType = resultOf(ctx, callee.returnType, expected.isAwaited);
            const types::TypeArgumentInference::Result result{callee.genericTypeParameters, returnType};
            if (expected.place == types::ExpectedTypeContext::Place::VALUE)
            {
                return inference.applyExpectedType(result, expected.expectedClassName, bindings, call.location);
            }
            // The loop takes elements of a subclass, a cast any object: what the
            // arguments say stands.
            const bool isLoopedArray = expected.place == types::ExpectedTypeContext::Place::LOOP_SOURCE &&
                ::types::TypeConversionUtils::hasArraySuffix(returnType);
            auto withExpected = bindings;
            try
            {
                inference.applyExpectedType(result,
                                            isLoopedArray ? expected.extractGenericArguments().front() + "[]"
                                                          : expected.expectedClassName,
                                            withExpected, call.location);
                bindings = std::move(withExpected);
            }
            catch (const errors::TypeException&)
            {
            }
            return {};
        }

        // Whether a lambda among the arguments may say what `typeParameter` is.
        bool isInLambda(const CallTypeArguments::Call& call, const CallTypeArguments::FunctionMetadata& callee,
                        const std::string& typeParameter)
        {
            for (size_t i = 0; i < call.arguments.size() && i < callee.parameterTypes.size(); ++i)
            {
                if (dynamic_cast<const ast::nodes::expressions::LambdaNode*>(call.arguments[i].get()) &&
                    contains(::types::TypeConversionUtils::typeIdentifiers(callee.parameterTypes[i]), typeParameter))
                {
                    return true;
                }
            }
            return false;
        }

        // Whether that leaves it to the lambda, although the place of the call says
        // something: Object takes what comes, and a cast goes to a subclass as well.
        bool isLeftToLambda(const types::ExpectedTypeContext& expected, const CallTypeArguments::Call& call,
                            const CallTypeArguments::FunctionMetadata& callee, const std::string& typeParameter)
        {
            return expected.isActive && call.mayStayOpen && isInLambda(call, callee, typeParameter) &&
                (expected.expectedClassName == "Object" ||
                 expected.place == types::ExpectedTypeContext::Place::CAST_OPERAND);
        }

        // Whether that is no type to compare a parameter with: not known, null,
        // an array of anything, or a `List` without its type arguments.
        bool saysNothing(const CompilerContext& ctx, const std::string& argumentType)
        {
            const auto classDef = ctx.env->findClass(argumentType);
            const auto interfaceDef = ctx.env->findInterface(argumentType);
            return argumentType.empty() || argumentType == "array" || argumentType == "null" ||
                (classDef && !classDef->getGenericParameters().empty()) ||
                (interfaceDef && !interfaceDef->getGenericParameters().empty());
        }

        // The type parameters that a lambda, or another argument of unknown type,
        // would bind if its type was known.
        std::vector<std::string> leftToArguments(const CompilerContext& ctx,
                                                 const CallTypeArguments::FunctionMetadata& callee,
                                                 const std::vector<std::string>& argumentTypes,
                                                 const CallTypeArguments::Bindings& bindings)
        {
            auto open = types::TypeArgumentInference::openIn(callee, bindings);
            std::erase_if(open, [&](const std::string& typeParameter) {
                for (size_t i = 0; i < argumentTypes.size() && i < callee.parameterTypes.size(); ++i)
                {
                    const auto names = ::types::TypeConversionUtils::typeIdentifiers(callee.parameterTypes[i]);
                    if (saysNothing(ctx, argumentTypes[i]) && contains(names, typeParameter))
                    {
                        return false;
                    }
                }
                return true;
            });
            return open;
        }

        // Whether `wanted` is a supertype of what the arguments bind, and a lambda
        // may give it: `Animal a = service.fold(new Dog(), (x, i) -> new Cat())`.
        bool mayGiveWider(const CallTypeArguments::Call& call, const CallTypeArguments::FunctionMetadata& callee,
                          const std::string& typeParameter, const std::string& bound, const std::string& wanted)
        {
            return call.mayStayOpen && callee.returnType == typeParameter && bound != wanted && wanted != "Object" &&
                !types::NullableSpelling::isPrimitive(bound) && isInLambda(call, callee, typeParameter);
        }

        [[noreturn]] void throwNullArgument(const CallTypeArguments::Call& call,
                                            const CallTypeArguments::FunctionMetadata& callee,
                                            const CallTypeArguments::Bindings& bindings, size_t position)
        {
            const std::string& typeParameter = callee.parameterTypes[position];
            const std::string type = bindings.at(typeParameter);
            std::string written;
            for (const std::string& name : callee.genericTypeParameters)
            {
                const auto bound = bindings.find(name);
                written += (written.empty() ? "" : ", ") + (bound == bindings.end() ? "..." : bound->second) +
                    (name == typeParameter ? "?" : "");
            }
            throw errors::TypeException(
                "Cannot pass nullable value to non-nullable parameter " + std::to_string(position + 1) + " of '" +
                    call.name + "'. '" + types::TypeParameterRename::undo(typeParameter) + "' is '" + type +
                    "' in this call: add a null check, or write '" + call.name + "<" + written +
                    ">(...)' where null is meant.",
                call.location);
        }
    }

    CallTypeArguments::Bindings CallTypeArguments::infer(const CompilerContext& ctx, const Call& call,
                                                         const FunctionMetadata& callee)
    {
        const types::TypeArgumentInference inference(*ctx.env, ctx.typeValidator);
        const auto argumentTypes = ctx.typeInference.argumentTypeNames(call.arguments, callee, call.mayBeUnknown);
        auto bindings = inference.fromArguments(callee, argumentTypes, call.location);
        auto left = leftToArguments(ctx, callee, argumentTypes, bindings);
        const auto expected = ctx.getCurrentExpectedTypeContext();
        const Bindings said = applyExpected(ctx, inference, call, callee, bindings);
        for (const auto& [typeParameter, wanted] : said)
        {
            if (mayGiveWider(call, callee, typeParameter, bindings.at(typeParameter), wanted))
            {
                left.push_back(typeParameter);
                bindings.erase(typeParameter);
            }
            else if (expected.takesNull && callee.returnType == typeParameter && contains(left, typeParameter) &&
                     types::TypeArgumentInference::boundsAdmitNull(callee, typeParameter))
            {
                // `Dog? d = service.convert(1, x -> find(x));`
                bindings[typeParameter] = ::types::TypeConversionUtils::stripNullable(wanted) + "?";
            }
        }
        std::erase_if(bindings, [&](const auto& bound) {
            return contains(left, bound.first) && isLeftToLambda(expected, call, callee, bound.first);
        });
        if (const auto refused = inference.admitNull(callee, argumentTypes, said, bindings))
        {
            throwNullArgument(call, callee, bindings, *refused);
        }

        auto open = types::TypeArgumentInference::openIn(callee, bindings);
        std::erase_if(open, [&](const std::string& name) { return call.mayStayOpen && contains(left, name); });
        if (!open.empty() && !call.mayBeUnknown)
        {
            throw types::TypeArgumentInference::notInferred(open, call.kind, call.name, call.location);
        }
        return bindings;
    }

    void CallTypeArguments::requireBounds(const CompilerContext& ctx, const Call& call,
                                          const FunctionMetadata& callee, const Bindings& bindings)
    {
        const auto& bounds = callee.genericTypeParameterBounds;
        if (std::all_of(bounds.begin(), bounds.end(), [](const auto& ofOne) { return ofOne.empty(); }))
        {
            return;
        }
        const auto violation = types::GenericBoundChecker(*ctx.env).checkCall(
            call.kind + " '" + call.name + "'",
            registration::recordedTypeParameters(callee.genericTypeParameters, bounds), bindings,
            typeParametersInScope(ctx));
        if (violation)
        {
            throw errors::TypeException(types::TypeParameterRename::undo(violation->message), call.location);
        }
    }
}

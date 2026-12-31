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
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        bool contains(const std::vector<std::string>& names, const std::string& name)
        {
            return std::find(names.begin(), names.end(), name) != names.end();
        }

        // What a call stands for, and what is expected of it there.
        struct Use
        {
            types::ExpectedTypeContext expected;
            std::string result;  // under an `await`, what its promise holds
            std::string target;  // "" when nothing is expected
        };

        Use useOf(const CompilerContext& ctx, const types::TypeArgumentInference& inference,
                  const std::string& returnType)
        {
            const auto expected = ctx.getCurrentExpectedTypeContext();
            const bool isReference = expected.expectedType == value::ValueType::OBJECT ||
                expected.expectedType == value::ValueType::ARRAY;
            const std::string result = expected.isAwaited ? inference.awaited(returnType) : returnType;
            if (!expected.isActive || !isReference || returnType.empty())
            {
                return {expected, result, ""};
            }
            const bool isLoopedArray = expected.place == types::ExpectedTypeContext::Place::LOOP_SOURCE &&
                ::types::TypeConversionUtils::hasArraySuffix(result);
            return {expected, result,
                    isLoopedArray ? expected.extractGenericArguments().front() + "[]" : expected.expectedClassName};
        }

        // The type arguments that the target says, when every argument fits them.
        std::optional<CallTypeArguments::Bindings> ofTarget(const CompilerContext& ctx, const Use& use,
                                                            const CallTypeArguments::Call& call,
                                                            const CallTypeArguments::FunctionMetadata& callee)
        {
            return use.target.empty() ? std::nullopt
                                      : ctx.typeInference.typeArgumentsForTarget(callee, use.result, use.target,
                                                                                 call.arguments, call.mayBeUnknown);
        }

        // What the arguments say; when they disagree, what the target does:
        // `Pair<Object> p = pair(new Dog(), new Rock());`.
        CallTypeArguments::Bindings ofArguments(const CompilerContext& ctx,
                                                const types::TypeArgumentInference& inference, const Use& use,
                                                const CallTypeArguments::Call& call,
                                                const CallTypeArguments::FunctionMetadata& callee,
                                                const std::vector<std::string>& argumentTypes)
        {
            const bool isUntold = use.target.empty() ||
                inference.saidByTarget({callee.genericTypeParameters, use.result}, use.target).empty();
            using Widen = types::TypeInferenceEngine::Widen;
            const auto widen = ctx.typeInference.widenFor(call.arguments, call.mayBeUnknown);
            try
            {
                auto said = ctx.typeInference.typeArgumentsSaid(call.arguments, callee, argumentTypes, call.location,
                                                                isUntold ? widen : Widen::NO);
                // `Pair<Box<Dog?>> p = new Pair<>(new Box<>(dog), new Box<>(null));`
                const bool isRefused = !isUntold && !ctx.typeInference.takesArguments(callee, said, call.arguments);
                const auto found = isRefused ? ofTarget(ctx, use, call, callee) : std::nullopt;
                return found ? *found : said;
            }
            catch (const errors::TypeException&)
            {
                const auto found = ofTarget(ctx, use, call, callee);
                if (!found)
                {
                    throw;
                }
                return *found;
            }
        }

        // Binds what is open to what the place of the call expects, and returns
        // what that says of each type parameter.
        CallTypeArguments::Bindings applyExpected(const CompilerContext& ctx,
                                                  const types::TypeArgumentInference& inference, const Use& use,
                                                  const CallTypeArguments::Call& call,
                                                  const CallTypeArguments::FunctionMetadata& callee,
                                                  CallTypeArguments::Bindings& bindings)
        {
            using Place = types::ExpectedTypeContext::Place;
            if (use.target.empty())
            {
                return {};
            }
            const types::TypeArgumentInference::Result result{callee.genericTypeParameters, use.result};
            const bool isValue = use.expected.place == Place::VALUE;
            CallTypeArguments::Bindings said;
            auto withExpected = bindings;
            try
            {
                said = inference.applyExpectedType(result, use.target, withExpected, call.location);
            }
            catch (const errors::TypeException&)
            {
                // The loop takes elements of a subclass: what the arguments say stands.
                const auto found =
                    use.expected.place == Place::LOOP_SOURCE ? std::nullopt : ofTarget(ctx, use, call, callee);
                if (!found && isValue)
                {
                    throw;
                }
                // A cast takes any object.
                withExpected = found.value_or(bindings);
                said = inference.saidByTarget(result, use.target);
            }
            bindings = std::move(withExpected);
            return isValue ? said : CallTypeArguments::Bindings{};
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
        const Use use = useOf(ctx, inference, callee.returnType);
        const auto& expected = use.expected;
        auto bindings = ofArguments(ctx, inference, use, call, callee, argumentTypes);
        auto left = leftToArguments(ctx, callee, argumentTypes, bindings);
        const Bindings said = applyExpected(ctx, inference, use, call, callee, bindings);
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
            inference.requireShapes(callee, argumentTypes, open, call.kind, call.name, call.location);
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

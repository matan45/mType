#include "InstanceCallee.hpp"
#include <algorithm>
#include <optional>
#include "CallTypeArguments.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/NullableSpelling.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    InstanceCallee::InstanceCallee(const CompilerContext& context, ast::MethodCallNode& call,
                                   const std::string& receiverType, const std::string& callName)
        : ctx(context)
        , node(call)
        , receiver(TypeConversionUtils::stripNullable(receiverType))
        , className(TypeConversionUtils::extractBaseTypeName(receiver))
        , declaredName(callName)
        , onInterface(!className.empty() && !ctx.env->findClass(className) && ctx.env->findInterface(className))
    {
        findDeclaration();
        bindTypeArguments();
    }

    bool InstanceCallee::isClassMethod() const
    {
        // MYT-614, MYT-620: a call on a receiver of unknown type has the bare
        // method name, under which the program holds only top-level and native
        // functions (`indexOf`, a script's own `add`): never the callee.
        return !onInterface && declaredName.find("::") != std::string::npos;
    }

    void InstanceCallee::findDeclaration()
    {
        const types::SupertypeProjector projector(*ctx.env);
        // `this` of a class with type parameters is typed without them.
        const std::string ownType = ctx.typeInference.withOwnTypeArguments(receiver);
        typeBindings = projector.ownerBindings(ownType, className).value_or(Bindings{});
        // MYT-620: an inherited method's metadata is registered under the class
        // that declares it ("ArrayList::add/T"), and its type parameters are
        // bound through the receiver's supertype: `m.add(3)` on a
        // `MyList extends ArrayList<Int>` takes an `Int`.
        if (const auto receiverClass = className.empty() ? nullptr : ctx.env->findClass(className))
        {
            const auto declared = receiverClass->findDeclaredMethodForCallName(declaredName, node.getArgumentCount(),
                                                                               *ctx.env);
            definition = declared.method;
            if (declared.method && declared.definingClassName != receiverClass->getName())
            {
                declaredName = declared.qualifiedName;
                if (auto ownerBindings = projector.ownerBindings(ownType, declared.definingClassName))
                {
                    // Only the declaring class's: a type parameter of the
                    // receiver's class may have the same name.
                    typeBindings = std::move(*ownerBindings);
                }
            }
        }
        metadata = isClassMethod() ? ctx.program.getFunction(declaredName) : nullptr;
        if (metadata)
        {
            // Else the method is abstract, of a library's class, or not
            // compiled yet: the overload that was chosen, as it is declared.
            definition = nullptr;
        }
    }

    void InstanceCallee::bindTypeArguments()
    {
        // MYT-597: an interface receiver's method is the interface's signature,
        // its own or an inherited one.
        std::optional<std::vector<std::string>> declared;
        if (onInterface)
        {
            declared = ctx.typeInference.interfaceMethodTypeParameters(receiver, node.getMethodName(),
                                                                       node.getArgumentCount());
        }
        else if (metadata || definition)
        {
            declared = ownTypeParameters();
        }
        if (declared && (declared->empty() || node.hasGenericTypeArguments()))
        {
            requireTypeArgumentCount(declared->size());
        }

        requireObjectTypeArguments(node.getGenericTypeArguments(), node.getLocation());
        typeArguments = declared && !declared->empty() ? givenTypeArguments() : node.getGenericTypeArguments();
        for (size_t i = 0; declared && i < declared->size() && i < typeArguments.size(); ++i)
        {
            // A method's type parameter cannot hide one of the class
            // (MethodCompilerHelper rejects it), so one map holds both.
            typeBindings[(*declared)[i]] = typeArguments[i];
            // MYT-630: the method that runs is chosen at run time and may name
            // its type parameters differently; the callee's frame renames them
            // (utils::bindPositionalTypeArgs).
            positional["#" + std::to_string(i)] = typeArguments[i];
        }
    }

    void InstanceCallee::requireTypeArgumentCount(size_t declared) const
    {
        const size_t written = node.getGenericTypeArguments().size();
        if (written == declared)
        {
            return;
        }
        if (declared == 0)
        {
            throw errors::TypeException("Method '" + className + "::" + node.getMethodName() +
                                            "' is not generic but used with type arguments",
                                        node.getLocation());
        }
        throw errors::TypeException("Method '" + node.getMethodName() + "' expects " + std::to_string(declared) +
                                        " type argument(s), but got " + std::to_string(written),
                                    node.getLocation());
    }

    std::vector<std::string> InstanceCallee::givenTypeArguments()
    {
        const std::string& name = node.getMethodName();
        std::vector<std::string> given = node.getGenericTypeArguments();
        const auto signature = ctx.typeInference.genericMethodSignature(&node, receiver);
        if (!signature)
        {
            if (!given.empty())
            {
                return given;
            }
            throw errors::TypeException("Generic method '" + name + "' requires explicit type arguments here, like '" +
                                            name + "<Type>(...)'",
                                        node.getLocation());
        }
        // An interface method may be used like `stream.map(x -> x * 2)`.
        const CallTypeArguments::Call call{"method", name, node.getArguments(), node.getLocation(), onInterface};
        const auto& typeParameters = signature->genericTypeParameters;
        Bindings byName;
        for (size_t i = 0; i < given.size() && i < typeParameters.size(); ++i)
        {
            byName[typeParameters[i]] = given[i];
        }
        const bool isInferred = given.empty();
        if (isInferred)
        {
            byName = CallTypeArguments::infer(ctx, call, *signature);
        }
        CallTypeArguments::requireBounds(ctx, call, *signature, byName);
        if (!isInferred)
        {
            return given;
        }
        if (isObjectOfPrimitive(signature->returnType, byName))
        {
            resultType = "";
        }
        if (resultType || byName.size() < typeParameters.size() ||
            (onInterface && holdsPrimitive(signature->returnType, byName)))
        {
            for (const std::string& typeParameter : typeParameters)
            {
                partlyBound.push_back(byName[typeParameter]);
            }
            return given; // none
        }
        resultType = ::types::TypeSubstitutionService().resolveGenericType(signature->returnType, byName);
        for (const std::string& typeParameter : typeParameters)
        {
            given.push_back(byName.at(typeParameter));
        }
        return given;
    }

    bool InstanceCallee::isPrimitive(const std::string& type, const Bindings& byName)
    {
        const auto bound = byName.find(type);
        return bound != byName.end() && types::NullableSpelling::isPrimitive(bound->second);
    }

    bool InstanceCallee::isObjectOfPrimitive(const std::string& returnType, const Bindings& byName) const
    {
        const auto expected = ctx.getCurrentExpectedTypeContext();
        return onInterface && expected.isActive && expected.expectedClassName == "Object" &&
            isPrimitive(returnType, byName);
    }

    bool InstanceCallee::holdsPrimitive(const std::string& returnType, const Bindings& byName) const
    {
        if (ctx.getCurrentExpectedTypeContext().isAwaited &&
            ::types::BuiltinPromise::isNamedBy(returnType, ctx.env.get()))
        {
            return false; // `await service.later(1)` is an int
        }
        const auto arguments = ::types::TypeSubstitutionService().extractTypeArguments(
            TypeConversionUtils::stripNullable(returnType));
        return std::any_of(arguments.begin(), arguments.end(), [&](const std::string& argument) {
            return isPrimitive(argument, byName) || holdsPrimitive(argument, byName);
        });
    }

    std::vector<types::ExpectedParameter> InstanceCallee::parameters() const
    {
        std::vector<types::ExpectedParameter> parameters;
        if (receiver.empty())
        {
            // The `y` of `stream.map(x -> x).filter(y -> y == 4)` has an open type, too.
            parameters = ctx.typeInference.openReceiverParameters(&node);
        }
        else if (onInterface)
        {
            // MYT-614: of the interface that declares the method, the
            // receiver's own or one it extends: `add` of List<Int> is declared
            // on Collection.
            parameters = ctx.typeInference
                             .interfaceMethodExpectedParameterTypes(
                                 receiver, node.getMethodName(), node.getArgumentCount(),
                                 typeArguments.empty() ? partlyBound : typeArguments)
                             .value_or(std::vector<types::ExpectedParameter>{});
        }
        else
        {
            const auto typeParameters = calleeTypeParameters(
                ctx, ownTypeParameters(), false,
                TypeConversionUtils::extractBaseTypeName(declaredName.substr(0, declaredName.find("::"))));
            const auto types = declaredParameterTypes();
            for (size_t i = 0; i < types.size(); ++i)
            {
                parameters.push_back(expectedParameter(types[i], typeParameters, typeBindings));
                parameters.back().takesNull = declaresNullable(i);
            }
        }
        for (auto& parameter : parameters)
        {
            // Without the `?` of a `Holder<Int?>`: its `T` takes a boxed int
            // like `Int` does (MYT-727).
            parameter.takesNull = parameter.takesNull || TypeConversionUtils::isNullableType(parameter.type);
            parameter.type = TypeConversionUtils::stripNullable(parameter.type);
        }
        return parameters;
    }

    std::vector<std::string> InstanceCallee::ownTypeParameters() const
    {
        if (metadata)
        {
            return metadata->genericTypeParameters;
        }
        return definition ? types::TypeInferenceEngine::namesOf(definition->getGenericTypeParameters())
                          : std::vector<std::string>{};
    }

    bool InstanceCallee::declaresNullable(size_t position) const
    {
        if (metadata)
        {
            const auto& nullable = metadata->parameterNullable; // the first one is `this`
            return position + 1 < nullable.size() && nullable[position + 1];
        }
        return definition && definition->isParameterNullable(position);
    }

    std::vector<std::string> InstanceCallee::declaredParameterTypes() const
    {
        std::vector<std::string> types;
        if (metadata)
        {
            // The first one is `this`.
            types.assign(metadata->parameterTypes.begin() + (metadata->parameterTypes.empty() ? 0 : 1),
                         metadata->parameterTypes.end());
        }
        else if (definition)
        {
            for (const auto& [name, type] : definition->getUnifiedParameters())
            {
                types.push_back(type ? type->toString() : "void");
            }
        }
        return types;
    }
}

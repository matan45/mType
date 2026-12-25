#include "InstanceCallee.hpp"
#include <optional>
#include "GenericScopeHelper.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    InstanceCallee::InstanceCallee(const CompilerContext& context, const ast::MethodCallNode& call,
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
        if (metadata || definition)
        {
            declared = ownTypeParameters();
        }
        else if (onInterface && node.hasGenericTypeArguments())
        {
            declared = ctx.typeInference.interfaceMethodTypeParameters(receiver, node.getMethodName(),
                                                                       node.getArgumentCount());
        }
        if (declared)
        {
            requireTypeArgumentCount(declared->size());
        }

        const auto& typeArguments = node.getGenericTypeArguments();
        requireObjectTypeArguments(typeArguments, node.getLocation());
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
        if (written == 0)
        {
            throw errors::TypeException("Generic method '" + node.getMethodName() +
                                            "' requires explicit type arguments. " +
                                            "Phase 1 does not support type inference for method calls.",
                                        node.getLocation());
        }
        throw errors::TypeException("Method '" + node.getMethodName() + "' expects " + std::to_string(declared) +
                                        " type argument(s), but got " + std::to_string(written),
                                    node.getLocation());
    }

    std::vector<types::ExpectedParameter> InstanceCallee::parameters() const
    {
        std::vector<types::ExpectedParameter> parameters;
        if (onInterface)
        {
            // MYT-614: of the interface that declares the method, the
            // receiver's own or one it extends: `add` of List<Int> is declared
            // on Collection.
            parameters = ctx.typeInference
                             .interfaceMethodExpectedParameterTypes(receiver, node.getMethodName(),
                                                                    node.getArgumentCount(),
                                                                    node.getGenericTypeArguments())
                             .value_or(std::vector<types::ExpectedParameter>{});
        }
        else
        {
            const auto typeParameters = calleeTypeParameters(
                ctx, ownTypeParameters(), false,
                TypeConversionUtils::extractBaseTypeName(declaredName.substr(0, declaredName.find("::"))));
            for (const std::string& type : declaredParameterTypes())
            {
                parameters.push_back(expectedParameter(type, typeParameters, typeBindings));
            }
        }
        for (auto& parameter : parameters)
        {
            // Without the `?` of a `Holder<Int?>`: its `T` takes a boxed int
            // like `Int` does (MYT-727).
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

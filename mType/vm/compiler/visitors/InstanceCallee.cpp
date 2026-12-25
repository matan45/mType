#include "InstanceCallee.hpp"
#include <optional>
#include "GenericScopeHelper.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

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
        // MYT-614, MYT-620: a receiver that is no class (an interface, a type
        // parameter, an unknown type) keeps the bare method name, under which
        // the program holds only top-level and native functions (`indexOf`, a
        // script's own `add`): never the callee.
        return !onInterface && declaredName.find("::") != std::string::npos;
    }

    void InstanceCallee::findDeclaration()
    {
        const types::SupertypeProjector projector(*ctx.env);
        typeBindings = projector.ownerBindings(receiver, className).value_or(Bindings{});
        // MYT-620: an inherited method's metadata is registered under the class
        // that declares it ("ArrayList::add/T"), and its type parameters are
        // bound through the receiver's supertype: `m.add(3)` on a
        // `MyList extends ArrayList<Int>` takes an `Int`.
        if (const auto receiverClass = className.empty() ? nullptr : ctx.env->findClass(className))
        {
            const auto declared = receiverClass->findDeclaredMethodForCallName(declaredName, node.getArgumentCount());
            definition = declared.method;
            if (declared.method && declared.definingClassName != receiverClass->getName())
            {
                declaredName = declared.qualifiedName;
                if (auto ownerBindings = projector.ownerBindings(ctx.typeInference.withOwnTypeArguments(receiver),
                                                                 declared.definingClassName))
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
        if (metadata)
        {
            declared = metadata->genericTypeParameters;
        }
        else if (definition)
        {
            declared = types::TypeInferenceEngine::namesOf(definition->getGenericTypeParameters());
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

    std::vector<std::string> InstanceCallee::parameterTypes() const
    {
        const ::types::TypeSubstitutionService substitution;
        std::vector<std::string> types = declaredParameterTypes();
        for (std::string& type : types)
        {
            // Without the `?` of a `Holder<Int?>`: its `T` takes a boxed int
            // like `Int` does (MYT-727).
            type = TypeConversionUtils::stripNullable(substitution.resolveGenericType(type, typeBindings));
        }
        return types;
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
        else if (onInterface)
        {
            // MYT-614: of the interface that declares the method, the
            // receiver's own or one it extends: `add` of List<Int> is declared
            // on Collection.
            types = ctx.typeInference
                        .interfaceMethodExpectedParameterTypes(receiver, node.getMethodName(), node.getArgumentCount())
                        .value_or(std::vector<std::string>{});
        }
        return types;
    }
}

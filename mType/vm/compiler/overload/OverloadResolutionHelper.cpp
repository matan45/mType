#include "OverloadResolutionHelper.hpp"
#include <cstddef>
#include "CandidateBounds.hpp"
#include "OwnFunctionOverloads.hpp"
#include "StaticMemberOwner.hpp"
#include "../../../environment/registry/FunctionRegistry.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../errors/NoMatchingOverloadException.hpp"
#include "../../../errors/AmbiguousCallException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::overload
{
    using runtimeTypes::global::FunctionDefinition;
    using runtimeTypes::klass::MethodDefinition;
    using runtimeTypes::klass::SignatureUtils;
    using ::types::TypeConversionUtils;

    namespace
    {
        // The declared parameters without `this`, as error messages show them.
        std::string signatureOf(const MethodDefinition& method)
        {
            auto parameters = method.getParametersWithTypes();
            if (!method.isStatic() && !parameters.empty() && parameters[0].first == "this")
            {
                parameters.erase(parameters.begin());
            }
            return SignatureUtils::generateTypeSignature(parameters);
        }

        std::string signatureOf(const FunctionDefinition& function)
        {
            return SignatureUtils::generateTypeSignature(function.getParameters());
        }

        template <typename Overload>
        std::vector<std::string> signaturesOf(const std::vector<std::shared_ptr<Overload>>& overloads)
        {
            std::vector<std::string> signatures;
            for (const auto& overload : overloads)
            {
                signatures.push_back(signatureOf(*overload));
            }
            return signatures;
        }
    }

    OverloadResolutionHelper::OverloadResolutionHelper(visitors::CompilerContext& context)
        : ctx(context)
    {
    }

    template <typename Overload>
    std::shared_ptr<Overload> OverloadResolutionHelper::chosen(
        const std::string& calledName, const OverloadResolutionResult<Overload>& result,
        const std::vector<std::shared_ptr<Overload>>& overloads,
        const std::vector<value::ParameterType>& argumentTypes, const std::vector<std::string>& typeArguments,
        const ast::SourceLocation& location)
    {
        if (!result.isAmbiguous && result.selectedOverload && !result.nullArgument)
        {
            return result.selectedOverload;
        }
        const auto candidates = typeArguments.empty()
            ? overloads : OverloadResolver::withTypeParameterCount(overloads, typeArguments.size());
        if (!result.isAmbiguous)
        {
            if (const auto sole = OverloadResolver::soleWithParameterCount(candidates, argumentTypes.size()))
            {
                return sole;
            }
        }
        std::vector<std::string> argumentNames;
        for (const auto& type : argumentTypes)
        {
            argumentNames.push_back(SignatureUtils::getTypeName(type));
        }
        if (result.isAmbiguous)
        {
            throw errors::AmbiguousCallException(calledName, signaturesOf(result.ambiguousCandidates), argumentNames,
                                                 location);
        }
        if (result.nullArgument)
        {
            throw errors::NoMatchingOverloadException(calledName, signaturesOf(candidates), argumentNames,
                                                      *result.nullArgument, location);
        }
        throw errors::NoMatchingOverloadException(calledName, signaturesOf(candidates), argumentNames,
                                                  result.brokenBounds, location);
    }

    std::shared_ptr<MethodDefinition> OverloadResolutionHelper::chooseMethod(
        const std::string& qualifiedName, const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        const std::string& receiverType, const std::vector<std::shared_ptr<MethodDefinition>>& overloads,
        const Arguments& arguments, const std::vector<std::string>& typeArguments,
        const ast::SourceLocation& location) const
    {
        if (overloads.size() == 1)
        {
            return overloads.front();
        }
        const auto argumentTypes = ctx.typeInference.inferArgumentParameterTypes(arguments);
        const auto [candidates, result] =
            ctx.typeInference.resolveMethodCall(classDef, receiverType, overloads, argumentTypes, typeArguments);
        return chosen(qualifiedName, result, candidates, argumentTypes, typeArguments, location);
    }

    std::string OverloadResolutionHelper::resolveInstanceMethodOverload(
        const std::string& className, const std::string& methodName, const Arguments& arguments,
        const ast::SourceLocation& location, const std::vector<std::string>& typeArguments)
    {
        const std::string baseClassName =
            TypeConversionUtils::extractBaseTypeName(TypeConversionUtils::stripNullable(className));
        const auto classDef = ctx.env->findClass(baseClassName);
        const auto overloads = classDef ? classDef->getAllInstanceMethodOverloadsInHierarchy(methodName)
                                        : std::vector<std::shared_ptr<MethodDefinition>>{};
        if (overloads.empty())
        {
            // Of an interface; the runtime reports a name nothing declares.
            return ctx.typeInference.interfaceCallName(className, methodName, arguments.size()).value_or(methodName);
        }
        const auto method = chooseMethod(baseClassName + "::" + methodName, classDef, className, overloads, arguments,
                                         typeArguments, location);

        // UnifiedType preserves generic signatures (e.g., UnaryFunction<T>);
        // the unified parameters skip 'this' already.
        std::vector<std::string> typeNames;
        for (const auto& [paramName, type] : method->getUnifiedParameters())
        {
            typeNames.push_back(SignatureUtils::signatureType(type ? type->toString() : "void"));
        }
        const std::string owner = ctx.typeInference.methodOwnerClassName(baseClassName, method);
        return SignatureUtils::buildQualifiedName(owner.empty() ? baseClassName : owner, methodName,
                                                  SignatureUtils::generateTypeSignatureFromNames(typeNames));
    }

    std::string OverloadResolutionHelper::resolveStaticMethodOverload(
        const std::string& className, const std::string& methodName, const Arguments& arguments,
        const ast::SourceLocation& location, const std::vector<std::string>& typeArguments)
    {
        const std::string baseClassName =
            TypeConversionUtils::extractBaseTypeName(TypeConversionUtils::stripNullable(className));
        const auto classDef = ctx.env->findClass(baseClassName);
        const auto overloads = classDef ? classDef->getAllStaticMethodOverloadsInHierarchy(methodName)
                                        : std::vector<std::shared_ptr<MethodDefinition>>{};
        if (overloads.empty())
        {
            return baseClassName + "::" + methodName;
        }
        const std::string qualifiedName = baseClassName + "::" + methodName;
        const auto method = chooseMethod(qualifiedName, classDef, "", overloads, arguments, typeArguments, location);
        // The call itself asks for the bounds of the type arguments that it infers.
        const auto& typeParameters = method->getGenericTypeParameters();
        if (!typeArguments.empty() && CandidateBounds::hasBounds(typeParameters))
        {
            const auto broken = CandidateBounds(*ctx.env, ctx.typeValidator).violation(
                {"function '" + qualifiedName + "'", typeParameters, {}, method->getParametersWithTypes()}, {},
                typeArguments);
            if (broken)
            {
                throw errors::TypeException(*broken, location);
            }
        }
        // After the declaring class (MYT-608: an inherited static is called on its owner).
        return StaticMemberOwner::mangledName(classDef, baseClassName, methodName, method);
    }

    std::string OverloadResolutionHelper::resolveFunctionOverload(
        const std::string& functionName, const Arguments& arguments, const ast::SourceLocation& location,
        const std::vector<std::string>& typeArguments)
    {
        const auto registry = ctx.env->getFunctionRegistry();
        const auto declared = registry ? registry->getAllFunctionOverloads(functionName)
                                       : OwnFunctionOverloads::Overloads{};
        if (declared.empty())
        {
            return functionName;
        }
        auto function = declared.front();
        if (declared.size() > 1 || function->getParameters().size() != arguments.size())
        {
            const auto argumentTypes = ctx.typeInference.inferArgumentParameterTypes(arguments);
            const OverloadResolver::Caller caller{ctx.typeInference.getTypeParameterMayBeNull(), &ctx.typeValidator};
            const auto resolve = [&](const OwnFunctionOverloads::Overloads& among) {
                return OverloadResolver::resolveFunctionOverload(among, argumentTypes, typeArguments, *ctx.env, caller);
            };
            const auto overloads = OwnFunctionOverloads::forCall(declared, resolve);
            function = chosen(functionName, resolve(overloads), overloads, argumentTypes, typeArguments, location);
        }
        const std::string signature = signatureOf(*function);
        return signature.empty() ? functionName : functionName + "/" + signature;
    }
}

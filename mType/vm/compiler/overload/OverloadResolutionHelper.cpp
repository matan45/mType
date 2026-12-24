#include "OverloadResolutionHelper.hpp"
#include <cstddef>
#include <cstdint>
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

        size_t parameterCountOf(const MethodDefinition& method)
        {
            // The built-in Object.equals(Object) records no unified
            // parameters: `p.equals()` chose it for having none.
            const auto& parameters = method.getParametersWithTypes();
            const bool countsThis = !parameters.empty() && parameters[0].first == "this";
            const size_t declared = method.getUnifiedParameters().size();
            return declared + (countsThis ? 1 : 0) == parameters.size() ? declared : SIZE_MAX;
        }

        size_t parameterCountOf(const FunctionDefinition& function)
        {
            return function.getParameters().size();
        }

        // MYT-608: the only overload taking `argumentCount` arguments, or
        // nullptr when none or several do. When no overload accepts the
        // arguments, resolving to that one lets the parameter check name the
        // mismatch ("parameter 1 expects Bx<Num> but got Bx<Tag>") instead of
        // "no matching overload".
        template <typename Overload>
        std::shared_ptr<Overload> soleOverloadWithArity(const std::vector<std::shared_ptr<Overload>>& overloads,
                                                        size_t argumentCount)
        {
            std::shared_ptr<Overload> only;
            for (const auto& overload : overloads)
            {
                if (parameterCountOf(*overload) != argumentCount)
                {
                    continue;
                }
                if (only)
                {
                    return nullptr;
                }
                only = overload;
            }
            return only;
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
        if (!result.isAmbiguous && result.selectedOverload)
        {
            return result.selectedOverload;
        }
        const auto candidates = typeArguments.empty()
            ? overloads : OverloadResolver::withTypeParameterCount(overloads, typeArguments.size());
        const auto sole = result.isAmbiguous ? nullptr : soleOverloadWithArity(candidates, argumentTypes.size());
        if (sole)
        {
            return sole;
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
        throw errors::NoMatchingOverloadException(calledName, signaturesOf(candidates), argumentNames, location);
    }

    std::shared_ptr<MethodDefinition> OverloadResolutionHelper::chooseMethod(
        const std::string& qualifiedName, const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
        const std::vector<std::shared_ptr<MethodDefinition>>& overloads, const Arguments& arguments,
        const std::vector<std::string>& typeArguments, const ast::SourceLocation& location) const
    {
        if (overloads.size() == 1)
        {
            return overloads.front();
        }
        const auto argumentTypes = ctx.typeInference.inferArgumentParameterTypes(arguments);
        // MYT-608: the class chain's type parameters are generic in the
        // candidates' parameter types; any class (`Bx`) is compared as a class.
        const auto typeParameters = OverloadResolver::classTypeParameters(classDef);
        const auto result = OverloadResolver::resolveMethodOverload(overloads, argumentTypes, typeArguments,
                                                                    *ctx.env, &typeParameters);
        return chosen(qualifiedName, result, overloads, argumentTypes, typeArguments, location);
    }

    std::string OverloadResolutionHelper::resolveInstanceMethodOverload(
        const std::string& className, const std::string& methodName, const Arguments& arguments,
        const ast::SourceLocation& location, const std::vector<std::string>& typeArguments)
    {
        const std::string baseClassName =
            TypeConversionUtils::extractBaseTypeName(TypeConversionUtils::stripNullable(className));
        const auto classDef = ctx.env->findClass(baseClassName);
        if (!classDef)
        {
            // Runtime handles class-not-found error.
            return methodName;
        }
        const auto overloads = classDef->getAllInstanceMethodOverloadsInHierarchy(methodName);
        if (overloads.empty())
        {
            // Runtime handles method-not-found error.
            return methodName;
        }
        const auto method = chooseMethod(baseClassName + "::" + methodName, classDef, overloads, arguments,
                                         typeArguments, location);

        // UnifiedType preserves generic signatures (e.g., UnaryFunction<T>);
        // the unified parameters skip 'this' already.
        std::vector<std::string> typeNames;
        for (const auto& [paramName, type] : method->getUnifiedParameters())
        {
            typeNames.push_back(type ? type->toString() : "void");
        }
        return SignatureUtils::buildQualifiedName(baseClassName, methodName,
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
        const auto method = chooseMethod(baseClassName + "::" + methodName, classDef, overloads, arguments,
                                         typeArguments, location);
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
        if (declared.size() > 1 || parameterCountOf(*function) != arguments.size())
        {
            const auto argumentTypes = ctx.typeInference.inferArgumentParameterTypes(arguments);
            const auto overloads = OwnFunctionOverloads::forCall(declared, [&] { return argumentTypes; }, *ctx.env);
            const auto result = OverloadResolver::resolveFunctionOverload(overloads, argumentTypes, typeArguments,
                                                                          *ctx.env);
            function = chosen(functionName, result, overloads, argumentTypes, typeArguments, location);
        }
        const std::string signature = signatureOf(*function);
        return signature.empty() ? functionName : functionName + "/" + signature;
    }
}

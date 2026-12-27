#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include <cstddef>
#include "DeclaredMethods.hpp"
#include "../overload/OverloadResolver.hpp"
#include "../registration/TypeParameterFacts.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/FunctionDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// A method call on a value that is typed by a type parameter.
namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;

    std::string TypeInferenceEngine::receiverByBound(const std::string& receiverType,
                                                     const ast::MethodCallNode& call) const
    {
        using Declared = DeclaredMethods::Result;
        const std::string& name = call.getMethodName();
        const size_t argCount = call.getArgumentCount();
        const auto bounds = typeParameterBounds
            ? typeParameterBounds(TypeConversionUtils::stripNullable(receiverType)) : std::nullopt;
        if (!bounds || DeclaredMethods::byClass(*environment, "Object", name, argCount) == Declared::Yes)
        {
            return receiverType;
        }
        std::vector<std::string> declaring;
        for (const auto& bound : *bounds)
        {
            const std::string base = TypeConversionUtils::extractBaseTypeName(bound);
            const Declared declared = environment->findClass(base)
                ? DeclaredMethods::byClass(*environment, base, name, argCount)
                : DeclaredMethods::byInterface(*environment, base, name, argCount);
            if (declared == Declared::Yes)
            {
                declaring.push_back(bound);
            }
        }
        if (declaring.size() > 1)
        {
            return boundOfCall(declaring, call);
        }
        return declaring.empty() ? receiverType : declaring.front();
    }

    std::string TypeInferenceEngine::boundOfCall(const std::vector<std::string>& bounds,
                                                 const ast::MethodCallNode& call) const
    {
        using runtimeTypes::global::FunctionDefinition;
        std::vector<std::shared_ptr<FunctionDefinition>> overloads;
        std::vector<std::string> boundOfOverload;
        for (const std::string& bound : bounds)
        {
            for (const DeclaredMember& method : methodsOfBound(bound, call))
            {
                std::vector<std::pair<std::string, value::ParameterType>> parameters;
                for (const std::string& declared : method.parameterTypes)
                {
                    const std::string type =
                        typeSeenByCaller({declared, method.ownerType, {}}, bound, {}).value_or(declared);
                    const value::ValueType valueType = valueTypeOfName(type);
                    const bool isReference = valueType == value::ValueType::OBJECT || valueType == value::ValueType::ARRAY;
                    parameters.emplace_back("", isReference ? value::ParameterType::forClass(type)
                                                            : value::ParameterType(valueType));
                }
                overloads.push_back(
                    std::make_shared<FunctionDefinition>(call.getMethodName(), value::ValueType::VOID, parameters));
                overloads.back()->setGenericTypeParameters(
                    registration::recordedTypeParameters(method.typeParameters, method.typeParameterBounds));
                boundOfOverload.push_back(bound);
            }
        }
        const auto chosen = overload::OverloadResolver::resolveFunctionOverload(
            overloads, inferArgumentParameterTypes(call.getArguments()), call.getGenericTypeArguments(), *environment,
            {typeParameterMayBeNull, typeValidator}).selectedOverload;
        const auto at = std::find(overloads.begin(), overloads.end(), chosen);
        // None fits, or two bounds declare the same method.
        return at == overloads.end() ? bounds.front() : boundOfOverload[at - overloads.begin()];
    }

    std::vector<TypeInferenceEngine::DeclaredMember> TypeInferenceEngine::methodsOfBound(
        const std::string& bound, const ast::MethodCallNode& call) const
    {
        const auto classDef = environment->findClass(TypeConversionUtils::extractBaseTypeName(bound));
        if (!classDef)
        {
            const auto method = calledInterfaceMethod(call, bound);
            return method ? std::vector<DeclaredMember>{*method} : std::vector<DeclaredMember>{};
        }
        std::vector<DeclaredMember> methods;
        for (const auto& method : classDef->getAllInstanceMethodOverloadsInHierarchy(call.getMethodName()))
        {
            if (method->getUnifiedParameters().size() == call.getArgumentCount())
            {
                methods.push_back(declaredMethod(*method, methodOwnerClassName(bound, method)));
            }
        }
        return methods;
    }
}

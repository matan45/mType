#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../environment/registry/FunctionRegistry.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../overload/OverloadResolver.hpp"
#include "../overload/OwnFunctionOverloads.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include "UnqualifiedCallTarget.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"

// Overload lookup for call-type inference: bytecode metadata by mangled name
// (findOverloadMetadata) and environment method definitions resolved through
// the OverloadResolver (resolveEnvironmentMethodCall).
namespace vm::compiler::types
{
    namespace rk = runtimeTypes::klass;


    namespace
    {
        std::string stripGenericArguments(std::string typeName)
        {
            typeName = ::types::TypeConversionUtils::stripNullable(typeName);
            size_t anglePos = typeName.find('<');
            if (anglePos != std::string::npos)
            {
                typeName = typeName.substr(0, anglePos);
            }
            return typeName;
        }
    }

    const bytecode::BytecodeProgram::FunctionMetadata* TypeInferenceEngine::findOverloadMetadata(
        const std::string& callName,
        size_t argCount,
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments) const
    {
        if (const auto* exact = program.getFunction(callName)) {
            return exact;
        }

        const auto matchingOverloads = program.findFunctionsCalled(callName);
        if (matchingOverloads.empty()) {
            return nullptr;
        }
        if (matchingOverloads.size() == 1) {
            return matchingOverloads[0];
        }

        const bytecode::BytecodeProgram::FunctionMetadata* bestMatch = nullptr;
        int bestScore = -1;

        for (const auto* overload : matchingOverloads) {
            std::optional<int> score = scoreOverloadCandidate(*overload, argCount, arguments);
            if (score && *score > bestScore) {
                bestScore = *score;
                bestMatch = overload;
            }
        }

        return bestMatch ? bestMatch : matchingOverloads[0];
    }

    std::string TypeInferenceEngine::callNameInContext(ast::FunctionCallNode* funcCall) const
    {
        const std::string& name = funcCall->getFunctionName();
        if (!environment)
        {
            return funcCall->getImportedName();
        }
        const std::string target = UnqualifiedCallTarget::nameOf(*funcCall, currentClassNode, inInstanceMethod,
                                                                 inStaticMethod, *environment);
        // A static method, or the class's own instance method: not a free function.
        const bool method = target.find("::") != std::string::npos ||
                            UnqualifiedCallTarget::instanceMethod(currentClassNode, inInstanceMethod, name,
                                                                  funcCall->getArgumentCount());
        return method ? target : freeFunctionOverloadName(funcCall);
    }

    std::string TypeInferenceEngine::freeFunctionOverloadName(ast::FunctionCallNode* funcCall) const
    {
        using Overloads = std::vector<std::shared_ptr<runtimeTypes::global::FunctionDefinition>>;
        const std::string& name = funcCall->getImportedName();
        const auto registry = environment->getFunctionRegistry();
        const Overloads declared = registry ? registry->getAllFunctionOverloads(name) : Overloads{};
        if (declared.size() < 2)
        {
            return name;
        }
        const Overloads overloads = overload::OwnFunctionOverloads::forCall(
            declared, [&] { return inferArgumentParameterTypes(funcCall->getArguments()); }, *environment);
        const auto chosen = overload::OverloadResolver::resolveFunctionOverload(
            overloads, inferArgumentParameterTypes(funcCall->getArguments()),
            funcCall->getGenericTypeArguments(), *environment).selectedOverload;
        if (!chosen)
        {
            return name;  // the call itself is reported when it compiles
        }
        const std::string signature = rk::SignatureUtils::generateTypeSignature(chosen->getParameters());
        const std::string mangled = signature.empty() ? name : name + "/" + signature;
        // A library's function has no metadata here: the bare name would
        // give the type of the program's own (MYT-718).
        return chosen->isFromLibrary() || program.getFunction(mangled) ? mangled : name;
    }

    const bytecode::BytecodeProgram::FunctionMetadata* TypeInferenceEngine::calledFunction(
        const std::string& resolvedName, size_t argCount) const
    {
        if (const auto* own = program.getFunction(resolvedName)) {
            return own;
        }
        if (resolvedName.find("::") != std::string::npos) {
            return classMethodSignature(resolvedName, argCount);
        }
        const auto functions = environment ? environment->getFunctionRegistry() : nullptr;
        return functions ? librarySignatures.find(*functions, resolvedName) : nullptr;
    }

    const bytecode::BytecodeProgram::FunctionMetadata* TypeInferenceEngine::findCallMetadata(
        ast::FunctionCallNode* funcCall) const
    {
        const std::string callName = callNameInContext(funcCall);
        const size_t argCount = funcCall->getArgumentCount();
        const auto& arguments = funcCall->getArguments();
        const size_t scope = callName.rfind("::");
        if (scope == std::string::npos || !environment) {
            const auto* own = findOverloadMetadata(callName, argCount, arguments);
            return own ? own : calledFunction(callName, argCount);
        }
        const std::string methodName = callName.substr(scope + 2);
        auto classDef = environment->findClass(
            ::types::TypeConversionUtils::extractBaseTypeName(callName.substr(0, scope)));
        if (isOverloadedMethod(classDef, methodName)) {
            const auto chosen = chooseMethodOverload(
                classDef, classDef->getAllStaticMethodOverloadsInHierarchy(methodName), arguments,
                funcCall->getGenericTypeArguments());
            return chosen ? classMethodSignature(overload::StaticMemberOwner::mangledName(
                                classDef, classDef->getName(), methodName, chosen), argCount)
                          : nullptr;
        }
        if (const auto* metadata = findOverloadMetadata(callName, argCount, arguments)) {
            return metadata;
        }
        for (auto current = classDef; current; current = current->getParentClass()) {
            if (!current->getAllStaticMethodOverloads(methodName).empty()) {
                // The receiver's own static hides its parents'. Without
                // function metadata (a class loaded from a library, MYT-613),
                // its declared signature answers.
                if (current != classDef) {
                    if (const auto* inherited =
                            findOverloadMetadata(current->getName() + "::" + methodName, argCount, arguments)) {
                        return inherited;
                    }
                }
                return classMethodSignature(callName + "$static", argCount);
            }
        }
        return nullptr;
    }

    // Ranks as OverloadResolver does, so the inferred overload is the one the
    // call compiles to (MYT-721: every class but the exact one scored 10).
    int TypeInferenceEngine::objectArgumentScore(const std::string& argClassName, const std::string& paramType) const
    {
        constexpr int UNKNOWN = 10;
        if (argClassName.empty() || !environment)
        {
            return UNKNOWN;
        }
        if (argClassName == paramType)
        {
            return 100;
        }
        const auto conversion = overload::OverloadResolver::analyzeParameterConversion(argClassName, paramType, *environment);
        switch (conversion.conversionType)
        {
        case overload::ConversionType::EXACT_MATCH:
            return 100;
        case overload::ConversionType::INHERITANCE:
            return std::max(20, 40 - conversion.inheritanceDistance);
        case overload::ConversionType::UNBOXING:
            return 15;
        default:
            return UNKNOWN;
        }
    }

    std::optional<int> TypeInferenceEngine::scoreOverloadCandidate(
        const bytecode::BytecodeProgram::FunctionMetadata& overload,
        size_t argCount,
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments) const
    {
        size_t expectedParamCount = overload.parameterCount;
        bool isInstanceMethod = !overload.isStatic;
        if (isInstanceMethod && expectedParamCount > 0) {
            expectedParamCount--;
        }

        if (expectedParamCount != argCount) {
            return std::nullopt;
        }

        int score = 0;
        size_t paramStartIdx = isInstanceMethod ? 1 : 0;

        for (size_t i = 0; i < argCount; ++i) {
            size_t paramIdx = paramStartIdx + i;
            if (paramIdx >= overload.parameterTypes.size()) {
                return std::nullopt;
            }

            value::ValueType argType = inferExpressionType(arguments[i].get());
            const std::string& paramType = overload.parameterTypes[paramIdx];

            if ((argType == value::ValueType::INT && paramType == "int") ||
                (argType == value::ValueType::FLOAT && paramType == "float") ||
                (argType == value::ValueType::STRING && paramType == "string") ||
                (argType == value::ValueType::BOOL && paramType == "bool")) {
                score += 100;
            }
            else if (argType == value::ValueType::INT && paramType == "float") {
                score += 50;
            }
            else if (::types::TypeConversionUtils::isBoxClassFor(argType, paramType)) {
                score += 40;
            }
            else if (argType == value::ValueType::OBJECT) {
                score += objectArgumentScore(inferExpressionClassName(arguments[i].get()), paramType);
            }
            else {
                return std::nullopt;
            }
        }

        return score;
    }

    // Overloaded methods register as "ClassName::method/paramTypes", so the
    // method path is the function lookup on the qualified name.
    const bytecode::BytecodeProgram::FunctionMetadata* TypeInferenceEngine::findInstanceMethodMetadata(
        const std::string& className,
        ast::MethodCallNode* methodCall) const
    {
        if (environment && isOverloadedMethod(environment->findClass(stripGenericArguments(className)),
                                              methodCall->getMethodName()))
        {
            return nullptr;  // resolveEnvironmentMethodCall chooses by the arguments
        }
        return findOverloadMetadata(
            className + "::" + methodCall->getMethodName(),
            methodCall->getArgumentCount(),
            methodCall->getArguments());
    }


    std::vector<value::ParameterType> TypeInferenceEngine::inferArgumentParameterTypes(
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments) const
    {
        std::vector<value::ParameterType> argTypes;
        argTypes.reserve(arguments.size());

        for (const auto& arg : arguments)
        {
            if (dynamic_cast<ast::NullNode*>(arg.get()))
            {
                argTypes.emplace_back(value::ValueType::NULL_TYPE);
                continue;
            }
            if (const auto* lambda = dynamic_cast<ast::LambdaNode*>(arg.get()))
            {
                argTypes.push_back(value::ParameterType::forLambda(lambda->getParameters().size()));
                continue;
            }

            value::ValueType basicType = inferExpressionType(arg.get());
            if (basicType == value::ValueType::OBJECT)
            {
                std::string className = inferExpressionClassName(arg.get());
                if (!className.empty())
                {
                    if (environment && environment->findInterface(className))
                    {
                        argTypes.emplace_back(value::ParameterType::forInterface(className));
                    }
                    else
                    {
                        argTypes.emplace_back(value::ParameterType::forClass(className));
                    }
                }
                else
                {
                    argTypes.emplace_back(basicType);
                }
            }
            else if (basicType == value::ValueType::ARRAY)
            {
                std::string arrayTypeName = inferExpressionClassName(arg.get());
                if (!arrayTypeName.empty())
                {
                    argTypes.emplace_back(value::ParameterType::forArray(arrayTypeName));
                }
                else
                {
                    argTypes.emplace_back(basicType);
                }
            }
            else
            {
                argTypes.emplace_back(basicType);
            }
        }

        return argTypes;
    }

    std::shared_ptr<rk::MethodDefinition> TypeInferenceEngine::resolveEnvironmentMethodCall(
        ast::MethodCallNode* methodCall) const
    {
        if (!methodCall || !environment)
        {
            return nullptr;
        }

        std::string className = stripGenericArguments(resolveMethodCallReceiverClassName(methodCall));
        if (className.empty())
        {
            return nullptr;
        }

        auto classDef = environment->findClass(className);
        if (!classDef)
        {
            return nullptr;
        }

        std::vector<std::shared_ptr<rk::MethodDefinition>> overloads =
            methodCall->getIsStaticCall()
                ? classDef->getAllStaticMethodOverloadsInHierarchy(methodCall->getMethodName())
                : classDef->getAllInstanceMethodOverloadsInHierarchy(methodCall->getMethodName());

        return chooseMethodOverload(classDef, overloads, methodCall->getArguments(),
                                    methodCall->getGenericTypeArguments());
    }

    bool TypeInferenceEngine::isOverloadedMethod(const std::shared_ptr<rk::ClassDefinition>& classDef,
                                                 const std::string& methodName) const
    {
        // Counted first: most names are declared once, and the lookups below
        // spell the signatures of the whole chain, for every call.
        size_t declared = 0;
        for (auto current = classDef; current; current = current->getParentClass())
        {
            const auto& instance = current->getInstanceMethods();
            const auto& statics = current->getStaticMethods();
            const auto own = instance.find(methodName);
            const auto ownStatic = statics.find(methodName);
            declared += (own == instance.end() ? 0 : own->second.size()) +
                        (ownStatic == statics.end() ? 0 : ownStatic->second.size());
        }
        return declared > 1 && classDef->getAllStaticMethodOverloadsInHierarchy(methodName).size() +
                                       classDef->getAllInstanceMethodOverloadsInHierarchy(methodName).size() > 1;
    }

    std::shared_ptr<rk::MethodDefinition> TypeInferenceEngine::chooseMethodOverload(
        const std::shared_ptr<rk::ClassDefinition>& classDef,
        const std::vector<std::shared_ptr<rk::MethodDefinition>>& overloads,
        const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
        const std::vector<std::string>& typeArguments) const
    {
        if (overloads.empty())
        {
            return nullptr;
        }
        // MYT-608: the same type-parameter scope the compiler resolves with.
        const auto typeParameters = overload::OverloadResolver::classTypeParameters(classDef);
        const auto result = overload::OverloadResolver::resolveMethodOverload(
            overloads, inferArgumentParameterTypes(arguments), typeArguments, *environment, &typeParameters);
        return result.isAmbiguous ? nullptr : result.selectedOverload;
    }
}

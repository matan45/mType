#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include "NullFlowPreview.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../environment/registry/FunctionRegistry.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../environment/registry/TypeCatalog.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../overload/AccessibleOverloads.hpp"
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
        return answerOnce(funcCall, &Answers::function, [&] { return resolveFreeFunction(funcCall); });
    }

    std::string TypeInferenceEngine::resolveFreeFunction(ast::FunctionCallNode* funcCall) const
    {
        using Overloads = std::vector<std::shared_ptr<runtimeTypes::global::FunctionDefinition>>;
        const std::string& name = funcCall->getImportedName();
        const auto registry = environment->getFunctionRegistry();
        const Overloads declared = registry ? registry->getAllFunctionOverloads(name) : Overloads{};
        if (declared.size() < 2)
        {
            return name;
        }
        const auto argumentTypes = inferArgumentParameterTypes(funcCall->getArguments());
        const auto resolve = [&](const Overloads& among) {
            return overload::OverloadResolver::resolveFunctionOverload(
                among, argumentTypes, funcCall->getGenericTypeArguments(), *environment,
                {typeParameterMayBeNull, typeValidator});
        };
        const auto chosen = resolve(overload::OwnFunctionOverloads::forCall(declared, resolve)).selectedOverload;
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
            const auto chosen = resolveMethodCall(
                classDef, "", classDef->getAllStaticMethodOverloadsInHierarchy(methodName),
                inferArgumentParameterTypes(arguments), funcCall->getGenericTypeArguments()).result.selectedOverload;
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
        NullFlowPreview flow(nullNarrowingTracker, *this);
        for (const auto& argument : arguments)
        {
            argTypes.push_back(argumentParameterType(argument.get()));
            flow.evaluate(argument.get());
        }
        return argTypes;
    }

    bool TypeInferenceEngine::mayHaveTypeOfTarget(ast::ASTNode* argument, const value::ParameterType& own) const
    {
        const bool isConditional = dynamic_cast<ast::nodes::expressions::TernaryExpNode*>(argument) != nullptr;
        const bool isCall = isConditional || diamondClass(argument) || dynamic_cast<ast::FunctionCallNode*>(argument) ||
            ast::nodes::classes::methodCallOf(argument) || dynamic_cast<ast::nodes::expressions::AwaitExpression*>(argument);
        const std::string type = isCall ? own.toString() : "";
        // `boxOf(null)`: an object, and not known of which class.
        const bool isUnknown = own.basicType == value::ValueType::VOID ||
            (own.basicType == value::ValueType::OBJECT && !own.className && !own.interfaceName);
        return isCall && (isConditional || isUnknown || type.find_first_of("<[") != std::string::npos);
    }

    value::ParameterType TypeInferenceEngine::argumentParameterType(ast::ASTNode* argument) const
    {
        if (dynamic_cast<ast::NullNode*>(argument))
        {
            return value::ParameterType(value::ValueType::NULL_TYPE);
        }
        if (const auto* lambda = dynamic_cast<ast::LambdaNode*>(argument))
        {
            return value::ParameterType::forLambda(lambda->getParameters().size());
        }
        if (const auto* literal = dynamic_cast<ast::ArrayLiteralNode*>(argument))
        {
            return value::ParameterType::forArrayLiteral(inferExpressionClassName(argument),
                                                         inferArgumentParameterTypes(literal->getElements()));
        }

        const value::ValueType basicType = inferExpressionType(argument);
        const bool reference = basicType == value::ValueType::OBJECT || basicType == value::ValueType::ARRAY;
        const std::string typeName = reference ? inferExpressionClassName(argument) : "";
        auto type = typeName.empty() ? value::ParameterType(basicType)
            : basicType == value::ValueType::ARRAY ? value::ParameterType::forArray(typeName)
            : environment && environment->findInterface(typeName) ? value::ParameterType::forInterface(typeName)
                                                                  : value::ParameterType::forClass(typeName);
        type.nullable = inferExpressionNullable(argument);
        if (const auto bounds = typeName.empty() || !typeParameterBounds ? std::nullopt : typeParameterBounds(typeName))
        {
            type.bounds = std::make_shared<const std::vector<std::string>>(*bounds);
        }
        if (mayHaveTypeOfTarget(argument, type))
        {
            type.typeForTarget = std::make_shared<const value::ParameterType::TypeForTarget>(
                [this, argument](const std::string& target) { return typeForTarget(argument, target); });
        }
        return type;
    }

    std::shared_ptr<rk::MethodDefinition> TypeInferenceEngine::resolveEnvironmentMethodCall(
        ast::MethodCallNode* methodCall) const
    {
        return !methodCall || !environment
            ? nullptr
            : answerOnce(methodCall, &Answers::method, [&] {
                  return chooseMethod(methodCall, resolveMethodCallReceiverClassName(methodCall));
              });
    }

    std::shared_ptr<rk::MethodDefinition> TypeInferenceEngine::chooseMethod(ast::MethodCallNode* methodCall,
                                                                           const std::string& receiverType) const
    {
        std::string className = stripGenericArguments(receiverType);
        if (className.empty())
        {
            return nullptr;
        }

        auto classDef = environment->findClass(className);
        if (!classDef)
        {
            return nullptr;
        }

        const auto overloads =
            methodCall->getIsStaticCall()
                ? classDef->getAllStaticMethodOverloadsInHierarchy(methodCall->getMethodName())
                : classDef->getAllInstanceMethodOverloadsInHierarchy(methodCall->getMethodName());

        return resolveMethodCall(classDef, methodCall->getIsStaticCall() ? "" : receiverType, overloads,
                                 inferArgumentParameterTypes(methodCall->getArguments()),
                                 methodCall->getGenericTypeArguments()).result.selectedOverload;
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

    overload::MethodChoice TypeInferenceEngine::resolveMethodCall(
        const std::shared_ptr<rk::ClassDefinition>& classDef, const std::string& receiverType,
        const std::vector<std::shared_ptr<rk::MethodDefinition>>& overloads,
        const std::vector<value::ParameterType>& argumentTypes, const std::vector<std::string>& typeArguments) const
    {
        auto callSite = overload::OverloadResolver::callSite(
            overloads, classDef, receiverType.empty() ? "" : withOwnTypeArguments(receiverType), *environment);
        callSite.caller = {typeParameterMayBeNull, typeValidator};
        const auto resolve = [&](const std::vector<std::shared_ptr<rk::MethodDefinition>>& among) {
            return overload::OverloadResolver::resolveMethodOverload(among, argumentTypes, typeArguments, *environment,
                                                                     callSite);
        };
        const std::string caller = currentClassNode ? currentClassNode->getClassName() : "";
        auto candidates = overload::AccessibleOverloads(*environment, caller)
                              .forCall(overloads, classDef, [&](const auto& accessible) {
                                  const auto result = resolve(accessible);
                                  return result.hasViableCandidates && !result.nullArgument;
                              });
        auto result = resolve(candidates);
        return {std::move(candidates), std::move(result)};
    }
}

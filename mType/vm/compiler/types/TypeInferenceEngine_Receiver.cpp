#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include <unordered_set>
#include <vector>
#include "SupertypeProjector.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

// MYT-603: receiver type arguments in member types. A method returning, or a
// field declared as, the owner class's type parameter used to be untyped on a
// parameterized receiver (`Bx<Num> b; b.get()` / `b.value`), so mismatches
// went unchecked.
namespace vm::compiler::types
{
    namespace
    {
    }

    std::string TypeInferenceEngine::applyReceiverTypeArguments(const std::string& declaredType,
                                                                const std::string& receiverType,
                                                                const std::string& ownerClass) const
    {
        if (ownerClass.empty() || !environment)
        {
            return declaredType;
        }
        auto bindings = SupertypeProjector(*environment).ownerBindings(
            ::types::TypeConversionUtils::stripNullable(receiverType), ownerClass);
        if (!bindings || bindings->empty())
        {
            return declaredType;
        }
        std::string substituted = ::types::TypeSubstitutionService().resolveGenericType(declaredType, *bindings);
        if (::types::TypeConversionUtils::canonicalTypeName(substituted) ==
                ::types::TypeConversionUtils::canonicalTypeName(declaredType) ||
            !namesOnlyKnownTypes(::types::TypeConversionUtils::stripNullable(substituted)))
        {
            return declaredType;
        }
        return substituted;
    }

    std::string TypeInferenceEngine::methodOwnerClassName(
        const std::string& receiverType,
        const std::shared_ptr<runtimeTypes::klass::MethodDefinition>& method) const
    {
        if (!method || !environment)
        {
            return "";
        }
        const std::string base = ::types::TypeConversionUtils::extractBaseTypeName(
            ::types::TypeConversionUtils::stripNullable(receiverType));
        for (auto cls = environment->findClass(base); cls; cls = cls->getParentClass())
        {
            for (const auto& overload : cls->getAllInstanceMethodOverloads(method->getName()))
            {
                if (overload == method)
                {
                    return cls->getName();
                }
            }
        }
        return "";
    }

    std::string TypeInferenceEngine::metadataOwnerClassName(
        const bytecode::BytecodeProgram::FunctionMetadata* metadata)
    {
        if (!metadata)
        {
            return "";
        }
        const size_t scope = metadata->name.find("::");
        return scope == std::string::npos ? "" : metadata->name.substr(0, scope);
    }

    bool TypeInferenceEngine::namesOnlyKnownTypes(const std::string& typeName) const
    {
        const auto identifiers = ::types::TypeConversionUtils::typeIdentifiers(typeName);
        for (const auto& name : identifiers)
        {
            const bool primitive = name == "int" || name == "float" || name == "bool" || name == "string";
            if (!primitive && !environment->findClass(name) && !environment->findInterface(name))
            {
                return false;
            }
        }
        return !identifiers.empty();
    }

    std::optional<std::string> TypeInferenceEngine::receiverFieldTypeName(const std::string& receiverType,
                                                                          const std::string& memberName,
                                                                          value::ValueType* fieldType) const
    {
        const std::string receiver = ::types::TypeConversionUtils::stripNullable(receiverType);
        auto classDef = environment->findClass(::types::TypeConversionUtils::extractBaseTypeName(receiver));
        if (!classDef)
        {
            return std::nullopt;
        }
        auto owner = classDef->getFieldOwnerInHierarchy(memberName, classDef);
        auto field = owner ? owner->getField(memberName) : nullptr;
        if (!field || !field->hasUnifiedType())
        {
            return std::nullopt;
        }
        if (fieldType)
        {
            *fieldType = field->getType();
        }

        const std::string declared = ::types::TypeConversionUtils::stripNullable(field->getUnifiedType()->toString());
        const std::string seen = ::types::TypeConversionUtils::stripNullable(
            applyReceiverTypeArguments(declared, receiver, owner->getName()));
        // A parameterized receiver or an inherited field used to be unknown
        // here; it stays unknown unless the type is fully resolved.
        const bool newlyReached = receiver.find('<') != std::string::npos || owner != classDef;
        if (newlyReached && !namesOnlyKnownTypes(seen))
        {
            return std::nullopt;
        }
        return seen;
    }

    std::optional<value::ValueType> TypeInferenceEngine::receiverFieldType(const std::string& receiverType,
                                                                           const std::string& memberName) const
    {
        value::ValueType type = value::ValueType::VOID;
        const auto typeName = receiverFieldTypeName(receiverType, memberName, &type);
        if (!typeName)
        {
            return std::nullopt;
        }
        const bool isArray = ::types::TypeConversionUtils::hasArraySuffix(*typeName) || typeName->find("Array<") == 0;
        return isArray ? value::ValueType::ARRAY : type;
    }

    std::string TypeInferenceEngine::receiverFieldClassName(const std::string& receiverType,
                                                            const std::string& memberName) const
    {
        const std::string typeName = receiverFieldTypeName(receiverType, memberName, nullptr).value_or("");
        const bool hasClass = typeName != "int" && typeName != "float" && typeName != "string" &&
                              typeName != "bool" && typeName != "void";
        return hasClass ? typeName : "";
    }

    // The interface that declares `methodName` with `argCount` parameters
    // (the receiver's own, or one it extends) and that signature; a null
    // signature when the receiver is not an interface or has no such method.
    TypeInferenceEngine::InterfaceMethod TypeInferenceEngine::findInterfaceMethod(
        const std::string& receiver, const std::string& methodName, size_t argCount) const
    {
        for (const auto& iface : interfaceHierarchy(receiver))
        {
            if (const auto* sig = iface->findMethod(methodName, argCount))
            {
                return {iface, sig};
            }
        }
        return {nullptr, nullptr};
    }

    std::vector<std::shared_ptr<runtimeTypes::klass::InterfaceDefinition>> TypeInferenceEngine::interfaceHierarchy(
        const std::string& receiver) const
    {
        std::vector<std::shared_ptr<runtimeTypes::klass::InterfaceDefinition>> hierarchy;
        std::vector<std::string> pending{::types::TypeConversionUtils::extractBaseTypeName(receiver)};
        std::unordered_set<std::string> visited;
        while (!pending.empty())
        {
            const std::string name = pending.back();
            pending.pop_back();
            auto iface = visited.insert(name).second ? environment->findInterface(name) : nullptr;
            if (!iface)
            {
                continue;
            }
            hierarchy.push_back(iface);
            for (const auto& extended : iface->getExtendedInterfaces())
            {
                pending.push_back(::types::TypeConversionUtils::extractBaseTypeName(extended));
            }
        }
        return hierarchy;
    }

    std::optional<std::string> TypeInferenceEngine::interfaceMethodReturnTypeName(
        const std::string& receiverType,
        ast::MethodCallNode* methodCall) const
    {
        const std::string receiver = ::types::TypeConversionUtils::stripNullable(receiverType);
        const InterfaceMethod method =
            findInterfaceMethod(receiver, methodCall->getMethodName(), methodCall->getArgumentCount());
        const auto* sig = method.signature;
        if (!sig || !sig->genericParameters.empty() || !sig->returnType)
        {
            return std::nullopt;
        }
        const std::string declared = sig->returnType->toString();
        const std::string seen = applyReceiverTypeArguments(declared, receiver, method.owner->getName());
        if (seen != declared)
        {
            return seen;
        }
        // MYT-609: a return type naming none of the interface's type
        // parameters (`int` of IntFunction.apply) is the call's type as
        // declared; only a parameter the receiver left unbound is unknown. It
        // was always unknown, so `x = fn.apply(1)` was an untyped local.
        std::vector<std::string> interfaceParams;
        for (const auto& param : method.owner->getGenericParameters())
        {
            interfaceParams.push_back(param.name);
        }
        if (!interfaceParams.empty() && mentionsUnboundTypeParameter(declared, interfaceParams))
        {
            return std::nullopt;
        }
        return declared;
    }

    std::optional<std::vector<std::string>> TypeInferenceEngine::interfaceMethodParameterTypeNames(
        const std::string& receiverType, const std::string& methodName, size_t argCount) const
    {
        const std::string receiver = ::types::TypeConversionUtils::stripNullable(receiverType);
        const InterfaceMethod method = findInterfaceMethod(receiver, methodName, argCount);
        if (!method.signature)
        {
            return std::nullopt;
        }
        std::vector<std::string> names;
        for (const auto& parameter : method.signature->parameters)
        {
            std::string seen;
            if (parameter.second)
            {
                seen = ::types::TypeConversionUtils::stripNullable(
                    applyReceiverTypeArguments(parameter.second->toString(), receiver, method.owner->getName()));
                if (!namesOnlyKnownTypes(seen))
                {
                    seen.clear();
                }
            }
            names.push_back(std::move(seen));
        }
        return names;
    }

    std::optional<std::vector<std::string>> TypeInferenceEngine::interfaceMethodTypeParameters(
        const std::string& receiverType, const std::string& methodName, size_t argCount) const
    {
        const InterfaceMethod method =
            findInterfaceMethod(::types::TypeConversionUtils::stripNullable(receiverType), methodName, argCount);
        if (!method.signature)
        {
            return std::nullopt;
        }
        std::vector<std::string> names;
        for (const auto& param : method.signature->genericParameters)
        {
            names.push_back(param.name);
        }
        return names;
    }

    std::vector<bool> TypeInferenceEngine::interfaceMethodParametersTakeNull(
        const std::string& receiverType, const std::string& methodName, size_t argCount) const
    {
        const std::string receiver = ::types::TypeConversionUtils::stripNullable(receiverType);
        const InterfaceMethod method = findInterfaceMethod(receiver, methodName, argCount);
        std::vector<bool> takesNull;
        if (!method.signature)
        {
            return takesNull;
        }
        for (size_t i = 0; i < method.signature->parameters.size(); ++i)
        {
            const auto& type = method.signature->parameters[i].second;
            takesNull.push_back(method.signature->isParameterNullable(i) ||
                                (type && memberTypeNullable(type->toString(), receiver, method.owner->getName())));
        }
        return takesNull;
    }

    std::optional<std::vector<std::string>> TypeInferenceEngine::interfaceMethodExpectedParameterTypes(
        const std::string& receiverType, const std::string& methodName, size_t argCount) const
    {
        const std::string receiver = ::types::TypeConversionUtils::stripNullable(receiverType);
        const InterfaceMethod method = findInterfaceMethod(receiver, methodName, argCount);
        if (!method.signature)
        {
            return std::nullopt;
        }
        const bool declaredByReceiver =
            method.owner->getName() == ::types::TypeConversionUtils::extractBaseTypeName(receiver);
        std::vector<std::string> types;
        for (const auto& parameter : method.signature->parameters)
        {
            std::string expected;
            if (parameter.second && declaredByReceiver)
            {
                expected = parameter.second->toString();
            }
            else if (parameter.second)
            {
                expected = ::types::TypeConversionUtils::stripNullable(
                    applyReceiverTypeArguments(parameter.second->toString(), receiver, method.owner->getName()));
                if (!namesOnlyKnownTypes(expected))
                {
                    expected.clear();
                }
            }
            types.push_back(std::move(expected));
        }
        return types;
    }

    std::vector<size_t> TypeInferenceEngine::interfaceMethodArities(
        const std::string& receiverType, const std::string& methodName) const
    {
        std::vector<size_t> arities;
        for (const auto& iface : interfaceHierarchy(::types::TypeConversionUtils::stripNullable(receiverType)))
        {
            for (const auto& signature : iface->getMethodSignatures())
            {
                if (signature.name == methodName)
                {
                    arities.push_back(signature.parameters.size());
                }
            }
        }
        std::sort(arities.begin(), arities.end());
        arities.erase(std::unique(arities.begin(), arities.end()), arities.end());
        return arities;
    }
}

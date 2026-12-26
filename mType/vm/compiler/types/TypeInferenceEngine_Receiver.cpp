#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include <unordered_set>
#include <vector>
#include "DeclaredMethods.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/InterfaceCallSignature.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// MYT-603: receiver type arguments in member types. A method returning, or a
// field declared as, the owner class's type parameter used to be untyped on a
// parameterized receiver (`Bx<Num> b; b.get()` / `b.value`), so mismatches
// went unchecked.
namespace vm::compiler::types
{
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
            if (!primitive && !environment->findClass(name) && !environment->findInterface(name) &&
                !::types::BuiltinPromise::isNamedBy(name, environment.get()) &&
                !(typeValidator && typeValidator->isTypeParameterInScope(name)))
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

        const auto seen = typeSeenByCaller({field->getUnifiedType()->toString(), owner->getName(), {}}, receiver, {});
        // A parameterized receiver or an inherited field used to be unknown
        // here; it stays unknown unless the type is fully resolved.
        const bool newlyReached = receiver.find('<') != std::string::npos || owner != classDef;
        if (!seen || (newlyReached && !namesOnlyKnownTypes(*seen)))
        {
            return std::nullopt;
        }
        return ::types::TypeConversionUtils::stripNullable(*seen);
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

    std::string TypeInferenceEngine::receiverByBound(const std::string& receiverType, const std::string& methodName,
                                                     size_t argCount) const
    {
        using Declared = DeclaredMethods::Result;
        const auto bounds = typeParameterBounds
            ? typeParameterBounds(::types::TypeConversionUtils::stripNullable(receiverType)) : std::nullopt;
        if (!bounds || DeclaredMethods::byClass(*environment, "Object", methodName, argCount) == Declared::Yes)
        {
            return receiverType;
        }
        for (const auto& bound : *bounds)
        {
            const std::string base = ::types::TypeConversionUtils::extractBaseTypeName(bound);
            const Declared declared = environment->findClass(base)
                ? DeclaredMethods::byClass(*environment, base, methodName, argCount)
                : DeclaredMethods::byInterface(*environment, base, methodName, argCount);
            if (declared == Declared::Yes)
            {
                return bound;
            }
        }
        return receiverType;
    }

    std::optional<std::string> TypeInferenceEngine::interfaceCallName(
        const std::string& receiverType, const std::string& methodName, size_t argCount) const
    {
        namespace rk = runtimeTypes::klass;
        const InterfaceMethod called = findInterfaceMethod(::types::TypeConversionUtils::stripNullable(receiverType),
                                                           methodName, argCount);
        return called.signature
            ? std::optional<std::string>(rk::SignatureUtils::buildQualifiedName(
                  called.owner->getName(), methodName, rk::InterfaceCallSignature::declared(*called.signature)))
            : std::nullopt;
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
        if (!sig || !sig->returnType)
        {
            return std::nullopt;
        }
        // MYT-609: a return type naming none of the interface's type
        // parameters (`int` of IntFunction.apply) is the call's type as
        // declared; only a parameter the receiver left unbound is unknown.
        return typeSeenByCaller({sig->returnType->toString(), method.owner->getName(), namesOf(sig->genericParameters)},
                                receiver, methodCall->getGenericTypeArguments());
    }

    std::optional<TypeInferenceEngine::DeclaredMember> TypeInferenceEngine::calledInterfaceMethod(
        const ast::MethodCallNode& methodCall, const std::string& receiver) const
    {
        const InterfaceMethod called = findInterfaceMethod(::types::TypeConversionUtils::stripNullable(receiver),
                                                           methodCall.getMethodName(), methodCall.getArgumentCount());
        if (!called.signature || !called.signature->returnType)
        {
            return std::nullopt;
        }
        const auto& signature = *called.signature;
        return DeclaredMember{signature.returnType->toString() + (signature.returnNullable ? "?" : ""),
                              called.owner->getName(), namesOf(signature.genericParameters)};
    }

    std::string TypeInferenceEngine::interfaceParameterType(const InterfaceMethod& method, const std::string& receiver,
                                                            const ::types::UnifiedTypePtr& declared,
                                                            const std::vector<std::string>& typeArguments) const
    {
        const auto seen = declared
            ? typeSeenByCaller({declared->toString(), method.owner->getName(),
                                namesOf(method.signature->genericParameters)}, receiver, typeArguments)
            : std::nullopt;
        return seen && namesOnlyKnownTypes(*seen) ? ::types::TypeConversionUtils::stripNullable(*seen) : "";
    }

    std::optional<std::vector<std::string>> TypeInferenceEngine::interfaceMethodParameterTypeNames(
        const std::string& receiverType, const std::string& methodName, size_t argCount,
        const std::vector<std::string>& typeArguments) const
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
            names.push_back(interfaceParameterType(method, receiver, parameter.second, typeArguments));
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
        return namesOf(method.signature->genericParameters);
    }

    std::vector<bool> TypeInferenceEngine::interfaceMethodParametersTakeNull(
        const std::string& receiverType, const std::string& methodName, size_t argCount,
        const std::vector<std::string>& typeArguments) const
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
                                (type && memberTypeNullable({type->toString(), method.owner->getName(),
                                                             namesOf(method.signature->genericParameters)},
                                                            receiver, typeArguments)));
        }
        return takesNull;
    }

    std::optional<std::vector<ExpectedParameter>> TypeInferenceEngine::interfaceMethodExpectedParameterTypes(
        const std::string& receiverType, const std::string& methodName, size_t argCount,
        const std::vector<std::string>& typeArguments) const
    {
        const std::string receiver = ::types::TypeConversionUtils::stripNullable(receiverType);
        const InterfaceMethod method = findInterfaceMethod(receiver, methodName, argCount);
        if (!method.signature)
        {
            return std::nullopt;
        }
        std::vector<ExpectedParameter> types;
        for (const auto& parameter : method.signature->parameters)
        {
            const std::string declared = parameter.second ? parameter.second->toString() : "";
            if (const auto seen = typeSeenByCaller({declared, method.owner->getName(),
                                                    namesOf(method.signature->genericParameters)},
                                                   receiver, typeArguments))
            {
                types.push_back({*seen, false});
                continue;
            }
            // What the receiver binds is known: the `T` of `map(Function<T, R> f)`.
            types.push_back({typeSeenByCaller({declared, method.owner->getName(), {}}, receiver, {}).value_or(declared),
                             true});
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

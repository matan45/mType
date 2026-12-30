#include "TypeInferenceEngine.hpp"
#include <cstddef>
#include <unordered_set>
#include "GenericPatternAnalyzer.hpp"
#include "../registration/TypeParameterFacts.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// MYT-613: the signature of a class method whose body is not in the program
// being compiled, built from the class definition. Function metadata is
// written when a method's body is compiled, so a method of a class loaded
// from a library's metadata never has any (its body is in the library), nor
// does an abstract method. Calls to those were not checked at all: any
// argument compiled, and a static call's result had no type.
namespace vm::compiler::types
{
    bool TypeInferenceEngine::hasInstanceMethod(const std::string& className, const std::string& methodName,
                                                size_t argCount) const
    {
        const auto classDef = environment ? environment->findClass(className) : nullptr;
        return classDef && classDef->findInstanceMethodInHierarchy(methodName, argCount) != nullptr;
    }

    namespace
    {
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;
        using MethodPtr = std::shared_ptr<runtimeTypes::klass::MethodDefinition>;
        using runtimeTypes::klass::SignatureUtils;

        struct ResolvedMethod
        {
            MethodPtr method;
            std::string owner;
        };

        const std::string kStaticSuffix = "$static";

        // The static method `name` stands for: the overload its signature
        // names, or the only overload with that many parameters. Searched
        // from the receiver class up its parents.
        ResolvedMethod findStatic(const ClassPtr& receiver, const std::string& name, size_t argCount)
        {
            std::string className;
            std::string simpleName = SignatureUtils::extractSimpleName(name);
            std::string typeSignature;
            const bool signed_ = SignatureUtils::hasSignature(name) &&
                                 SignatureUtils::parseQualifiedName(name, className, simpleName, typeSignature);
            for (ClassPtr current = receiver; current; current = current->getParentClass())
            {
                if (signed_)
                {
                    if (auto method = current->findStaticMethodByTypeSignature(simpleName, typeSignature))
                    {
                        return {method, current->getName()};
                    }
                    continue;
                }
                MethodPtr only;
                size_t matches = 0;
                for (const auto& overload : current->getAllStaticMethodOverloads(simpleName))
                {
                    if (overload->getParameters().size() == argCount)
                    {
                        only = overload;
                        ++matches;
                    }
                }
                if (matches == 1)
                {
                    return {only, current->getName()};
                }
                if (matches > 1)
                {
                    return {};  // which overload is meant is not known here
                }
            }
            return {};
        }

        ResolvedMethod findMethod(const ClassPtr& receiver, const std::string& name, bool isStatic, size_t argCount,
                                  const environment::Environment& environment)
        {
            if (!isStatic)
            {
                auto lookup = receiver->findDeclaredMethodForCallName(name, argCount, environment);
                if (lookup.method && !lookup.method->isStatic())
                {
                    return {lookup.method, lookup.definingClassName};
                }
            }
            return findStatic(receiver, name, argCount);
        }
    }

    const bytecode::BytecodeProgram::FunctionMetadata* TypeInferenceEngine::classMethodSignature(
        const std::string& resolvedName, size_t argCount) const
    {
        if (!environment)
        {
            return nullptr;
        }
        std::string name = resolvedName;
        bool isStatic = false;
        if (name.size() > kStaticSuffix.size() &&
            name.compare(name.size() - kStaticSuffix.size(), kStaticSuffix.size(), kStaticSuffix) == 0)
        {
            name.erase(name.size() - kStaticSuffix.size());
            isStatic = true;
        }
        const size_t scope = name.find("::");
        if (scope == std::string::npos)
        {
            return nullptr;
        }
        auto receiver = environment->findClass(::types::TypeConversionUtils::extractBaseTypeName(
            ::types::TypeConversionUtils::stripNullable(name.substr(0, scope))));
        if (!receiver)
        {
            return nullptr;
        }
        const ResolvedMethod resolved = findMethod(receiver, name, isStatic, argCount, *environment);
        // Also a method with a body: its class may be declared further down, so
        // that it has no function metadata yet. Such calls were not checked.
        // The synthesized `equals(Object)` answers false for null by design.
        if (!resolved.method || resolved.method->isSynthetic())
        {
            return nullptr;
        }

        auto known = classMethodSignatures.find(resolved.method.get());
        if (known != classMethodSignatures.end())
        {
            return known->second.get();
        }

        const auto& method = *resolved.method;
        const auto& declared = method.getUnifiedParameters();
        const size_t receiverSlots = method.isStatic() ? 0 : 1;
        // A record without declared parameter types (written before MYT-612)
        // proves nothing.
        std::unique_ptr<bytecode::BytecodeProgram::FunctionMetadata> signature;
        if (declared.size() + receiverSlots == method.getParameters().size())
        {
            signature = std::make_unique<bytecode::BytecodeProgram::FunctionMetadata>();
            signature->name = resolved.owner + "::" + method.getName();
            signature->isStatic = method.isStatic();
            signature->isAsync = method.getIsAsync();
            if (!method.isStatic())
            {
                signature->parameterNames.push_back("this");
                signature->parameterTypes.push_back(resolved.owner);
                signature->parameterNullable.push_back(false);
            }
            for (size_t i = 0; i < declared.size(); ++i)
            {
                signature->parameterNames.push_back(declared[i].first);
                signature->parameterTypes.push_back(declared[i].second ? declared[i].second->toString() : "void");
                signature->parameterNullable.push_back(method.isParameterNullable(i));
            }
            signature->parameterCount = signature->parameterNames.size();
            if (auto returnType = method.getUnifiedReturnType())
            {
                signature->returnType = returnType->toString() + (method.isReturnNullable() ? "?" : "");
            }
            else
            {
                signature->returnType = ::types::TypeConversionUtils::getTypeDisplayName(method.getReturnType());
            }
            registration::recordTypeParameters(method.getGenericTypeParameters(), signature->genericTypeParameters,
                                               signature->genericTypeParameterBounds);
            const std::unordered_set<std::string> typeParameters(signature->genericTypeParameters.begin(),
                                                                 signature->genericTypeParameters.end());
            for (const auto& type : signature->parameterTypes)
            {
                signature->parameterTypeParameterUsage.push_back(
                    GenericPatternAnalyzer::nestedTypeParameters(type, typeParameters));
            }
        }
        return classMethodSignatures.emplace(resolved.method.get(), std::move(signature)).first->second.get();
    }
}

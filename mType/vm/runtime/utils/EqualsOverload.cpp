#include "EqualsOverload.hpp"

#include <algorithm>
#include "InheritedTypeBindings.hpp"
#include "NullCheckUtils.hpp"
#include "../executors/TypeExecutor.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        // The parameter's type without `?` and type arguments.
        std::string baseName(const std::string& type)
        {
            const std::string name = ::types::TypeConversionUtils::stripNullable(type);
            return name.substr(0, name.find('<'));
        }

        const value::ParameterType& parameterOf(const runtimeTypes::klass::MethodDefinition& method)
        {
            return method.getParameters().back().second;  // after `this`
        }

        // The type parameter `name` of the class that declares the method,
        // null when `name` is a type. It hides a class of the same name.
        const ast::GenericTypeParameter* typeParameter(const EqualsOverload::Found& found, const std::string& name,
                                                       const environment::Environment& env)
        {
            const auto owner = env.findClass(found.definingClassName);
            if (!owner)
            {
                return nullptr;
            }
            const auto& declared = owner->getGenericParameters();
            const auto it = std::find_if(declared.begin(), declared.end(),
                                         [&](const auto& parameter) { return parameter.name == name; });
            return it == declared.end() ? nullptr : &*it;
        }

        // What the argument must be an instance of; "Object" when anything is.
        std::string requiredType(const EqualsOverload::Found& found,
                                 const runtimeTypes::klass::ObjectInstance& receiver,
                                 const environment::Environment& env)
        {
            const std::string type = baseName(found.method->getTypeSignature());
            const auto* parameter = typeParameter(found, type, env);
            if (!parameter)
            {
                return type;
            }
            if (const auto bound = inheritedTypeArgument(receiver, found.definingClassName, type))
            {
                return baseName(*bound);
            }
            const std::string limit = parameter->hasConstraints() ? baseName(parameter->constraints.front()) : "Object";
            return typeParameter(found, limit, env) ? "Object" : limit;
        }
    }

    bool EqualsOverload::needsArgumentCheck(const std::string& callName,
                                            const runtimeTypes::klass::MethodDefinition& method)
    {
        if (method.getName() != "equals" || method.isStatic() || method.getParameters().size() != 2)
        {
            return false;
        }
        const std::string declared = baseName(method.getTypeSignature());
        if (declared == "Object")
        {
            return false;
        }
        const size_t signature = callName.find('/');
        return signature == std::string::npos || baseName(callName.substr(signature + 1)) != declared;
    }

    bool EqualsOverload::rejects(const std::string& callName, const Found& found,
                                 const runtimeTypes::klass::ObjectInstance& receiver,
                                 std::span<const value::Value> args,
                                 const std::shared_ptr<environment::Environment>& env)
    {
        if (!found.method || args.size() != 1 || !needsArgumentCheck(callName, *found.method))
        {
            return false;
        }
        const auto& parameter = parameterOf(*found.method);
        if (isNullValue(args[0]))
        {
            return !parameter.nullable && !found.method->isParameterNullable(0);
        }
        const std::string type = requiredType(found, receiver, *env);
        const bool known = parameter.basicType != value::ValueType::OBJECT || env->findClass(type) ||
                           env->findInterface(type);
        return type != "Object" && known && !TypeExecutor::checkInstanceOfByName(args[0], type, env);
    }

    const runtimeTypes::klass::ClassDefinition* EqualsOverload::parameterClass(
        const Found& found, const environment::Environment& env)
    {
        const std::string type = baseName(found.method->getTypeSignature());
        return parameterOf(*found.method).basicType == value::ValueType::OBJECT && !typeParameter(found, type, env)
                   ? env.findClass(type).get()
                   : nullptr;
    }

    bool EqualsOverload::isExactly(const value::Value& argument,
                                   const runtimeTypes::klass::ClassDefinition* argumentClass)
    {
        if (!argumentClass)
        {
            return false;
        }
        if (value::isAnyObject(argument))
        {
            const auto* instance = value::asObjectInstanceRaw(argument);
            return instance && instance->getClassDefinitionRaw() == argumentClass;
        }
        if (value::isValueObject(argument))
        {
            const auto& object = value::asValueObject(argument);
            return object && object->getClassDefinition().get() == argumentClass;
        }
        return false;
    }
}

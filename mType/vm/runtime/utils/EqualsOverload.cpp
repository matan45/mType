#include "EqualsOverload.hpp"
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

    bool EqualsOverload::rejects(const std::string& callName, const runtimeTypes::klass::MethodDefinition* method,
                                 std::span<const value::Value> args,
                                 const std::shared_ptr<environment::Environment>& env)
    {
        if (!method || args.size() != 1 || !needsArgumentCheck(callName, *method))
        {
            return false;
        }
        const auto& parameter = parameterOf(*method);
        if (isNullValue(args[0]))
        {
            return !parameter.nullable && !method->isParameterNullable(0);
        }
        const std::string type = baseName(method->getTypeSignature());
        // A type parameter of the class (`equals(T other)`) names no class.
        const bool known = parameter.basicType != value::ValueType::OBJECT || env->findClass(type) ||
                           env->findInterface(type);
        return known && !TypeExecutor::checkInstanceOfByName(args[0], type, env);
    }

    const runtimeTypes::klass::ClassDefinition* EqualsOverload::parameterClass(
        const runtimeTypes::klass::MethodDefinition& method, const environment::Environment& env)
    {
        return parameterOf(method).basicType == value::ValueType::OBJECT
                   ? env.findClass(baseName(method.getTypeSignature())).get()
                   : nullptr;
    }

    const runtimeTypes::klass::ClassDefinition* EqualsOverload::classOf(const value::Value& argument)
    {
        if (value::isAnyObject(argument))
        {
            const auto* instance = value::asObjectInstanceRaw(argument);
            return instance ? instance->getClassDefinitionRaw() : nullptr;
        }
        if (value::isValueObject(argument))
        {
            const auto& object = value::asValueObject(argument);
            return object ? object->getClassDefinition().get() : nullptr;
        }
        return nullptr;
    }
}

#include "ObjectEqualsFallback.hpp"
#include "SupertypeProjector.hpp"
#include "TypeInferenceEngine.hpp"
#include "TypeValidator.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::types
{
    namespace
    {
        using ::types::TypeConversionUtils;
        constexpr const char* OBJECT = "Object";

        // Whether `type` is a type parameter of the code being compiled.
        bool isTypeParameter(const TypeInferenceEngine& inference, const std::string& type)
        {
            const auto* validator = inference.getTypeValidator();
            return validator && validator->isTypeParameterInScope(type);
        }

        bool isKnown(const environment::Environment& env, const std::string& type)
        {
            const std::string base = TypeConversionUtils::extractBaseTypeName(type);
            return TypeConversionUtils::hasArraySuffix(type) || env.findClass(base) || env.findInterface(base);
        }

        // Whether a value of class `argument` may go into `parameter`, type
        // arguments aside. True when a type is not known.
        bool mayTake(const environment::Environment& env, const TypeInferenceEngine& inference,
                     const std::string& parameter, const std::string& argument)
        {
            if (parameter != OBJECT && (isTypeParameter(inference, parameter) || isTypeParameter(inference, argument)))
            {
                return inference.getTypeValidator()->classifyObjectAssignment(parameter, argument) ==
                       TypeValidator::ObjectAssignability::Ok;
            }
            if (parameter == OBJECT || !isKnown(env, parameter))
            {
                return true;
            }
            const bool arrayArgument = TypeConversionUtils::hasArraySuffix(argument);
            if (arrayArgument || TypeConversionUtils::hasArraySuffix(parameter))
            {
                return arrayArgument && TypeConversionUtils::hasArraySuffix(parameter);
            }
            const std::string target = TypeConversionUtils::extractBaseTypeName(parameter);
            return TypeConversionUtils::extractBaseTypeName(argument) == target ||
                   SupertypeProjector(env).farthest(argument, target).has_value();
        }

        // The type of the only parameter, as the receiver binds it; empty when
        // the method does not have exactly one.
        std::string parameterType(const environment::Environment& env, const std::string& receiver,
                                  const std::string& owner, const runtimeTypes::klass::MethodDefinition& method)
        {
            const auto& parameters = method.getUnifiedParameters();
            if (parameters.size() != 1 || !parameters[0].second)
            {
                return "";
            }
            const std::string declared = TypeConversionUtils::stripNullable(parameters[0].second->toString());
            const auto bindings = SupertypeProjector(env).ownerBindings(receiver, owner);
            if (bindings)
            {
                if (const auto bound = bindings->find(declared); bound != bindings->end())
                {
                    return TypeConversionUtils::stripNullable(bound->second);
                }
            }
            return declared;
        }

        bool ownEqualsMayTake(const environment::Environment& env, const TypeInferenceEngine& inference,
                              const std::string& receiver, const std::string& argument)
        {
            auto classDef = env.findClass(TypeConversionUtils::extractBaseTypeName(receiver));
            for (; classDef && classDef->getName() != OBJECT; classDef = classDef->getParentClass())
            {
                for (const auto& method : classDef->getAllInstanceMethodOverloads("equals"))
                {
                    const std::string parameter = parameterType(env, receiver, classDef->getName(), *method);
                    if (!parameter.empty() && mayTake(env, inference, parameter, argument))
                    {
                        return true;
                    }
                }
            }
            return false;
        }
    }

    std::string ObjectEqualsFallback::receiverTypeOf(const environment::Environment& env,
                                                     const TypeInferenceEngine& inference,
                                                     const std::string& receiverType, const std::string& methodName,
                                                     const std::vector<std::unique_ptr<ast::ASTNode>>& arguments)
    {
        if (methodName != "equals" || arguments.size() != 1)
        {
            return receiverType;
        }
        const std::string receiver = TypeConversionUtils::stripNullable(receiverType);
        if (receiver.empty() || !env.findClass(TypeConversionUtils::extractBaseTypeName(receiver)) ||
            inference.isEffectivelyNullLiteral(arguments[0].get()))
        {
            return receiverType;
        }
        const std::string argument =
            TypeConversionUtils::stripNullable(inference.inferExpressionClassName(arguments[0].get()));
        const bool isKnownArgument = isTypeParameter(inference, argument) || isKnown(env, argument);
        if (argument.empty() || !isKnownArgument || ownEqualsMayTake(env, inference, receiver, argument))
        {
            return receiverType;
        }
        return OBJECT;
    }
}

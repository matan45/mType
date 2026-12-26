#include "ObjectEqualsFallback.hpp"
#include "SupertypeProjector.hpp"
#include "TypeInferenceEngine.hpp"
#include "TypeValidator.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include <functional>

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

        // The same for a primitive: it goes into its own type, an int into a
        // float, and into its box class.
        bool mayTakePrimitive(const environment::Environment& env, const TypeInferenceEngine& inference,
                              const std::string& parameter, value::ValueType argument)
        {
            const value::ValueType primitive = TypeConversionUtils::stringToValueType(parameter);
            if (primitive != value::ValueType::OBJECT)
            {
                return TypeConversionUtils::canImplicitlyConvert(argument, primitive);
            }
            return TypeConversionUtils::isBoxClassFor(argument, parameter) ||
                   isTypeParameter(inference, parameter) || !isKnown(env, parameter);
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

        using TakesArgument = std::function<bool(const std::string& parameter)>;

        bool ownEqualsMayTake(const environment::Environment& env, const std::string& receiver,
                              const TakesArgument& takesArgument)
        {
            auto classDef = env.findClass(TypeConversionUtils::extractBaseTypeName(receiver));
            for (; classDef && classDef->getName() != OBJECT; classDef = classDef->getParentClass())
            {
                for (const auto& method : classDef->getAllInstanceMethodOverloads("equals"))
                {
                    const std::string parameter = parameterType(env, receiver, classDef->getName(), *method);
                    if (!parameter.empty() && takesArgument(parameter))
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
        const value::ValueType type = inference.inferExpressionType(arguments[0].get());
        if (!TypeConversionUtils::boxClassOf(type).empty())
        {
            const bool own = ownEqualsMayTake(env, receiver, [&](const std::string& parameter) {
                return mayTakePrimitive(env, inference, parameter, type);
            });
            return own ? receiverType : OBJECT;
        }
        const std::string argument =
            TypeConversionUtils::stripNullable(inference.inferExpressionClassName(arguments[0].get()));
        if (argument.empty() || (!isTypeParameter(inference, argument) && !isKnown(env, argument)))
        {
            return receiverType;
        }
        const bool own = ownEqualsMayTake(env, receiver, [&](const std::string& parameter) {
            return mayTake(env, inference, parameter, argument);
        });
        return own ? receiverType : OBJECT;
    }
}

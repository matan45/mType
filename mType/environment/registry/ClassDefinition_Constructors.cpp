#include "ClassDefinition.hpp"
#include <climits>
#include <cstddef>
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"
#include "../../types/TypeConversionUtils.hpp"

// Constructor lookup: by arity, by the signature the compiler chose, and by
// the argument values (split out of ClassDefinition.cpp, MYT-721).
namespace runtimeTypes::klass
{
    namespace
    {
        // How well a value fits a parameter; lower is better.
        constexpr int EXACT = 0;
        constexpr int CONVERTED = 1;      // int -> float, int -> Int
        constexpr int SUBCLASS = 2;
        constexpr int UNKNOWN_FIT = 3;    // an interface, Object, a type parameter, an array
        constexpr int UNRELATED = 1000;   // chosen only when nothing fits

        value::ValueType tagForSelection(const value::Value& arg)
        {
            if (value::isInt(arg)) return value::ValueType::INT;
            if (value::isFloat(arg)) return value::ValueType::FLOAT;
            if (value::isBool(arg)) return value::ValueType::BOOL;
            if (value::isAnyString(arg)) return value::ValueType::STRING;  // MYT-317
            if (value::isVoid(arg) || value::isNullType(arg)) return value::ValueType::VOID;
            return value::ValueType::OBJECT;
        }

        const ClassDefinition* classOf(const value::Value& arg)
        {
            if (value::isValueObject(arg))
            {
                const auto valueObject = value::asValueObject(arg);
                return valueObject ? valueObject->getClassDefinition().get() : nullptr;
            }
            const auto* instance = value::isObject(arg) || value::isStackObject(arg)
                ? value::asObjectInstanceRaw(arg) : nullptr;
            return instance ? instance->getClassDefinition().get() : nullptr;
        }

        int objectFit(const value::Value& arg, const value::ParameterType& parameter)
        {
            const ClassDefinition* actual = classOf(arg);
            if (!actual || !parameter.className.has_value())
            {
                return UNKNOWN_FIT;
            }
            const std::string expected = ::types::TypeConversionUtils::extractBaseTypeName(
                ::types::TypeConversionUtils::stripNullable(*parameter.className));
            if (actual->getName() == expected) return EXACT;
            if (expected == "Object") return UNKNOWN_FIT;
            if (actual->isSubclassOf(expected)) return SUBCLASS;
            if (actual->implementsInterface(expected)) return UNKNOWN_FIT;
            return UNRELATED;
        }

        int fit(const value::Value& arg, const value::ParameterType& parameter)
        {
            const value::ValueType actual = tagForSelection(arg);
            const bool reference = parameter.basicType == value::ValueType::OBJECT ||
                                   parameter.basicType == value::ValueType::ARRAY;
            if (actual == value::ValueType::VOID)
            {
                return reference ? (parameter.nullable ? EXACT : UNKNOWN_FIT) : UNRELATED;
            }
            if (actual == value::ValueType::OBJECT)
            {
                return parameter.basicType == value::ValueType::OBJECT ? objectFit(arg, parameter)
                     : reference ? UNKNOWN_FIT : UNRELATED;
            }
            if (actual == parameter.basicType) return EXACT;
            if (::types::TypeConversionUtils::canImplicitlyConvert(actual, parameter.basicType)) return CONVERTED;
            if (parameter.basicType == value::ValueType::OBJECT && parameter.className.has_value() &&
                ::types::TypeConversionUtils::isBoxClassFor(
                    actual, ::types::TypeConversionUtils::stripNullable(*parameter.className)))
            {
                return CONVERTED;
            }
            return UNRELATED;
        }
    }

    ConstructorDefinition* ClassDefinition::findConstructor(size_t argCount) const
    {
        for (const auto& constructor : constructors) {
            if (constructor->getParameterCount() == argCount) {
                return constructor.get();
            }
        }
        return nullptr;
    }

    size_t ClassDefinition::countConstructors(size_t argCount) const
    {
        size_t count = 0;
        for (const auto& constructor : constructors) {
            count += constructor->getParameterCount() == argCount ? 1 : 0;
        }
        return count;
    }

    ConstructorDefinition* ClassDefinition::findConstructorBySignature(const std::string& signature,
                                                                       size_t argCount) const
    {
        for (const auto& constructor : constructors) {
            if (constructor->getParameterCount() == argCount && constructor->getTypeSignature() == signature) {
                return constructor.get();
            }
        }
        return nullptr;
    }

    ConstructorDefinition* ClassDefinition::selectConstructor(std::span<const value::Value> args,
                                                              const std::string* signature) const
    {
        return signature ? findConstructorBySignature(*signature, args.size()) : findConstructorByTypes(args);
    }

    ConstructorDefinition* ClassDefinition::findConstructorByTypes(std::span<const value::Value> args) const
    {
        // Almost every arity has one constructor: nothing to compare.
        if (countConstructors(args.size()) < 2) {
            return findConstructor(args.size());
        }

        ConstructorDefinition* best = nullptr;
        int bestScore = INT_MAX;
        for (const auto& constructor : constructors) {
            if (constructor->getParameterCount() != args.size()) {
                continue;
            }
            const auto& params = constructor->getParametersWithTypes();
            int score = 0;
            for (size_t i = 0; i < args.size(); ++i) {
                score += fit(args[i], params[i].second);
            }
            if (score < bestScore) {
                bestScore = score;
                best = constructor.get();
            }
        }
        return best;
    }
}

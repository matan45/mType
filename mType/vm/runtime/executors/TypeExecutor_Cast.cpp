#include "TypeExecutor.hpp"
#include <cstdint>
#include "../utils/NullCheckUtils.hpp"
#include "../utils/ErrorLocationHelper.hpp"
#include "../utils/CastCompatibility.hpp"
#include "../utils/LambdaInterface.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime
{
    value::Value TypeExecutor::castToInt(const value::Value& val) {
        if (value::isInt(val)) {
            return val;
        }
        if (value::isFloat(val)) {
            return static_cast<int64_t>(value::asFloat(val));
        }
        if (value::isBool(val)) {
            return value::asBool(val) ? static_cast<int64_t>(1) : static_cast<int64_t>(0);
        }
        if (value::isAnyString(val)) {
            // MYT-317: folds STRING_INLINE alongside heap STRING / INTERNED_STRING.
            std::string str(value::asStringView(val));
            try {
                return static_cast<int64_t>(std::stoll(str));
            } catch (...) {
                throwCastError("Cannot cast string to int: " + str);
            }
        }
        throwCastError("Cannot cast to int from this type");
    }

    value::Value TypeExecutor::castToFloat(const value::Value& val) {
        if (value::isFloat(val)) {
            return val;
        }
        if (value::isInt(val)) {
            return static_cast<double>(value::asInt(val));
        }
        if (value::isAnyString(val)) {
            // MYT-317: SSO-aware string→float cast.
            std::string str(value::asStringView(val));
            try {
                return std::stod(str);
            } catch (...) {
                throwCastError("Cannot cast string to float: " + str);
            }
        }
        throwCastError("Cannot cast to float from this type");
    }

    value::Value TypeExecutor::castToBool(const value::Value& val) {
        if (value::isBool(val)) {
            return val;
        }
        if (value::isInt(val)) {
            return value::asInt(val) != 0;
        }
        if (value::isFloat(val)) {
            return value::asFloat(val) != 0.0;
        }
        if (value::isAnyString(val)) {
            // MYT-317: SSO-aware. Non-empty strings of any form are true.
            return !value::asStringView(val).empty();
        }
        throwCastError("Cannot cast to bool from this type");
    }

    // MYT-611: one rule for object and value-object receivers
    // (utils::CastCompatibility): the cast fails when the object provably is
    // not an instance of the target. `(Child) parent` used to succeed, and a
    // class target's type arguments were ignored (`(Box<Num>) boxOfTag`).
    value::Value TypeExecutor::castToObject(const value::Value& val, const std::string& targetTypeName) {
        if (utils::isNullValue(val)) {
            return val;
        }
        if (value::isValueObject(val)) {
            return castValueObject(val, targetTypeName);
        }

        // MYT-724: a promise is an Object; it records no T, so a cast to
        // Promise<X> takes any promise, as `isClassOf` does.
        if (value::isAnyPromise(val)) {
            if (!::types::BuiltinPromise::isInstanceOf(targetTypeName, environment.get())) {
                throwCastError("Cannot cast Promise to " + targetTypeName);
            }
            return val;
        }

        // MYT-208: accept STACK_OBJECT — `(Point) p` on a stack-promoted local
        // is valid and cheap; raw pointer access is enough for the cast.
        if (!value::isAnyObject(val)) {
            // `(Comparable) x` for the x of `stream.map(n -> n + 1)`.
            if (const auto* box = boxOf(val, environment.get());
                box && utils::CastCompatibility::canCast(*box, box->getName(), targetTypeName, environment.get())) {
                return val;
            }
            return castLambda(val, targetTypeName);
        }

        auto* obj = value::asObjectInstanceRaw(val);
        if (!obj) {
            throwCastError("Cannot cast null to " + targetTypeName);
        }

        // A raw target is decided by class names alone, so the full type
        // (a string built from the bindings) is only needed otherwise.
        const bool rawTarget = targetTypeName.find('<') == std::string::npos;
        const auto* classDef = obj->getClassDefinitionRaw();
        const std::string receiverType = rawTarget ? classDef->getName() : reconstructObjectFullType(obj);
        if (!utils::CastCompatibility::canCast(*classDef, receiverType, targetTypeName, environment.get())) {
            throwIncompatibleCastError(rawTarget ? reconstructObjectFullType(obj) : receiverType, targetTypeName);
        }
        // The original value, for its tag (OBJECT or STACK_OBJECT): the raw
        // `obj` would silently match Value(bool) via pointer→bool decay.
        return val;
    }

    value::Value TypeExecutor::castValueObject(const value::Value& val, const std::string& targetTypeName) {
        const auto obj = value::asValueObject(val);
        if (!obj) {
            throwCastError("Cannot cast null to " + targetTypeName);
        }
        const bool rawTarget = targetTypeName.find('<') == std::string::npos;
        const std::string receiverType = rawTarget ? obj->getClassName() : reconstructValueObjectFullType(obj);
        if (!utils::CastCompatibility::canCast(*obj->getClassDefinition(), receiverType, targetTypeName,
                                               environment.get())) {
            throwIncompatibleCastError(rawTarget ? reconstructValueObjectFullType(obj) : receiverType, targetTypeName);
        }
        return val;
    }

    // MYT-744: a lambda is what it was made for, whatever holds it now.
    value::Value TypeExecutor::castLambda(const value::Value& val, const std::string& targetTypeName) {
        if (!value::isLambda(val)) {
            throwCastError("Cannot cast primitive type to " + targetTypeName);
        }
        if (!utils::LambdaInterface::canCast(val, targetTypeName, environment.get())) {
            const std::string type = utils::LambdaInterface::of(*value::asLambda(val));
            throwCastError("Cannot cast " + (type.empty() ? "a lambda" : "a lambda for " + type) + " to " +
                           targetTypeName);
        }
        return val;
    }

    void TypeExecutor::throwIncompatibleCastError(const std::string& className, const std::string& targetTypeName) {
        throwCastError("Cannot cast " + className + " to " + targetTypeName +
                      ": incompatible types in inheritance hierarchy");
    }

    void TypeExecutor::throwCastError(const std::string& message) {
        // MYT-608: a real ClassCastException instance (falling back to
        // RuntimeException, then Exception), so `catch (Exception e)` binds an
        // object whose getMessage() is the cast message. It used to throw a
        // bare string payload, which the catch variable then held.
        utils::ErrorLocationHelper::throwUserException(context, environment, "ClassCastException", message);
    }
}

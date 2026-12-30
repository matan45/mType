#include "TypeExecutor.hpp"
#include "../utils/LambdaInterface.hpp"
#include "../utils/RuntimeSubtypeChecker.hpp"
#include "../utils/TypeArgResolution.hpp"
#include "../utils/NullCheckUtils.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"

namespace vm::runtime
{
    bool TypeExecutor::isInstanceOfBoundType(const value::Value& val, const std::string& typeText)
    {
        std::string storage;
        const auto* bound = boundTypeName(typeText, storage);
        if (!bound) {
            throw errors::RuntimeException(
                "Type parameter '" + typeText + "' is not bound in this context");
        }
        return checkInstanceOfByName(val, *bound, environment);
    }

    bool TypeExecutor::checkInstanceofObject(
        const value::Value& val,
        const std::string& targetTypeName,
        environment::Environment* env) {
        if (val.tag() == value::ValueType::ARRAY) {
            return checkInstanceofArray(val, targetTypeName);
        }
        if (value::isAnyPromise(val)) {
            return ::types::BuiltinPromise::isInstanceOf(targetTypeName, env);  // MYT-724
        }
        // MYT-208: accept STACK_OBJECT — instanceof on a stack-promoted local
        // is a routine pattern (e.g. `if (p isClassOf Point)`).
        if (value::isAnyObject(val)) {
            return checkInstanceofObjectInstance(val, targetTypeName, env);
        }
        if (value::isValueObject(val)) {
            return checkInstanceofValueObject(val, targetTypeName, env);
        }
        if (const auto* box = boxOf(val, env)) {
            return utils::RuntimeSubtypeChecker::isInstance(*box, box->getName(), targetTypeName, env);
        }
        return value::isLambda(val) && utils::LambdaInterface::isInstance(val, targetTypeName, env);  // MYT-744
    }

    const runtimeTypes::klass::ClassDefinition* TypeExecutor::boxOf(const value::Value& val,
                                                                    const environment::Environment* env)
    {
        const std::string name = ::types::TypeConversionUtils::boxClassOf(
            value::isAnyString(val) ? value::ValueType::STRING : val.tag());
        return env && !name.empty() ? env->findClass(name).get() : nullptr;
    }

    bool TypeExecutor::isSameArrayType(const std::string& arrayType, const std::string& targetType)
    {
        return arrayType == targetType ||
               (arrayType.find('<') != std::string::npos &&
                ::types::TypeConversionUtils::canonicalTypeName(arrayType) ==
                    ::types::TypeConversionUtils::canonicalTypeName(targetType));
    }

    bool TypeExecutor::checkInstanceofArray(
        const value::Value& val,
        const std::string& targetTypeName)
    {
        // MYT-281: arrays participate as `Object` subtypes. `arr isClassOf
        // Object` is true for any array-shaped Value; `arr isClassOf T[]...`
        // is true when both rank and element type match.
        if (targetTypeName == "Object") {
            return true;
        }
        if (value::isNativeArray(val)) {
            auto arr = value::asNativeArray(val);
            return isSameArrayType(arr->getElementTypeName() + "[]", targetTypeName);
        }
        std::string multiDimFullName = reconstructMultiArrayTypeName(val);
        if (!multiDimFullName.empty()) {
            return multiDimFullName == targetTypeName;
        }
        return false;
    }

    bool TypeExecutor::checkInstanceofObjectInstance(
        const value::Value& val,
        const std::string& targetTypeName,
        environment::Environment* env)
    {
        auto* obj = value::asObjectInstanceRaw(val);
        if (!obj) {
            return false;
        }
        // MYT-610 (perf gate): a raw class target is decided by the
        // superclass chain alone (RuntimeSubtypeChecker::reachesByName), so
        // it needs no full type name. Rebuilding one made every miss in
        // `if (a isClassOf Dog)` hot loops twice as slow.
        const auto* classDef = obj->getClassDefinitionRaw();
        if (classDef && targetTypeName.find('<') == std::string::npos) {
            if (classDef->getName() == targetTypeName || classDef->isSubclassOf(targetTypeName)) {
                return true;
            }
            if (env && env->findClass(targetTypeName)) {
                return false;
            }
        }
        // Reconstruct FULL parameterized type ("Box<Int>") from runtime
        // bindings — classDef->getName() is the raw "Box" only (MYT-40
        // Option A). This is what enables `box isClassOf Box<Int>` to
        // discriminate from `Box<String>`.
        return utils::RuntimeSubtypeChecker::isInstance(
            *obj->getClassDefinition(), reconstructObjectFullType(obj), targetTypeName, env);
    }

    bool TypeExecutor::checkInstanceofValueObject(
        const value::Value& val,
        const std::string& targetTypeName,
        environment::Environment* env)
    {
        auto obj = value::asValueObject(val);
        if (!obj) {
            return false;
        }
        // Value classes can also be generic — mirror the ObjectInstance path.
        // Most value-class instances won't have bindings, so reconstruction
        // reduces to classDef->getName() in that case.
        return utils::RuntimeSubtypeChecker::isInstance(
            *obj->getClassDefinition(), reconstructValueObjectFullType(obj), targetTypeName, env);
    }
}

#include "TypeExecutor.hpp"
#include "../utils/RuntimeSubtypeChecker.hpp"
#include "../utils/NullCheckUtils.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../environment/registry/InterfaceDefinition.hpp"

namespace vm::runtime
{
    bool TypeExecutor::checkInstanceofObject(
        const value::Value& val,
        const std::string& targetTypeName,
        environment::Environment* env) {
        if (val.tag() == value::ValueType::ARRAY) {
            return checkInstanceofArray(val, targetTypeName);
        }
        // MYT-208: accept STACK_OBJECT — instanceof on a stack-promoted local
        // is a routine pattern (e.g. `if (p isClassOf Point)`).
        if (value::isAnyObject(val)) {
            return checkInstanceofObjectInstance(val, targetTypeName, env);
        }
        if (value::isValueObject(val)) {
            return checkInstanceofValueObject(val, targetTypeName, env);
        }
        return false;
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
            std::string fullName = arr->getElementTypeName() + "[]";
            return fullName == targetTypeName;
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

    TypeExecutor::TypeComponents TypeExecutor::extractTypeComponents(const std::string& typeName) {
        TypeComponents components;
        components.baseName = typeName;
        components.typeParams = "";

        size_t genericStart = typeName.find('<');
        if (genericStart != std::string::npos) {
            components.baseName = typeName.substr(0, genericStart);
            components.typeParams = typeName.substr(genericStart);
        }

        return components;
    }

    bool TypeExecutor::checkExactMatch(const std::string& className, const std::string& targetTypeName,
                                       const TypeComponents& classComp, const TypeComponents& targetComp) {
        if (className == targetTypeName) {
            return true;
        }
        // Base class match without type params (Box<Int> → Box).
        if (classComp.baseName == targetComp.baseName && targetComp.typeParams.empty()) {
            return true;
        }
        // Type erasure compatibility: erased → parameterized (Box → Box<Int>)
        // because mType uses type erasure at runtime.
        if (classComp.baseName == targetComp.baseName && classComp.typeParams.empty()) {
            return true;
        }
        return false;
    }

    bool TypeExecutor::checkUpcastMatch(std::shared_ptr<runtimeTypes::klass::ClassDefinition> classDef,
                                        const std::string& targetTypeName, const TypeComponents& targetComp,
                                        const std::string& baseClassName, const std::string& classTypeParams) {
        if (classDef->isSubclassOf(targetTypeName)) {
            return true;
        }
        // Upcast with base names (for generic types).
        if (classDef->isSubclassOf(targetComp.baseName)) {
            // Type parameters must match for generic upcast when target has them.
            if (!targetComp.typeParams.empty() && !classTypeParams.empty()) {
                return (classTypeParams == targetComp.typeParams);
            }
            return true;
        }
        return false;
    }

    bool TypeExecutor::checkDowncastMatch(const std::string& baseClassName, const std::string& baseTargetName,
                                          const std::string& classTypeParams, const std::string& targetTypeParams) {
        auto targetClass = environment->findClass(baseTargetName);
        if (!targetClass) {
            return false;
        }

        if (!targetClass->isSubclassOf(baseClassName)) {
            return false;
        }

        // Type parameters must match for valid generic downcast.
        if (!targetTypeParams.empty() && !classTypeParams.empty()) {
            return (classTypeParams == targetTypeParams);
        }
        return true;
    }

}

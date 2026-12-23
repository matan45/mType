#include "ReflectedValues.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../value/NativeArray.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/utils/BoxingUtils.hpp"
#include "../../vm/runtime/utils/CallBoundary.hpp"

namespace reflection
{
    using namespace value;
    using vm::runtime::utils::CallBoundary;
    using runtimeTypes::klass::ClassDefinition;

    namespace
    {
        // Bounded walks over a superclass chain.
        constexpr int MAX_CHAIN = 64;

        const char* boxClassOf(PrimitiveTypeTag tag)
        {
            switch (tag)
            {
            case PrimitiveTypeTag::INT: return "Int";
            case PrimitiveTypeTag::FLOAT: return "Float";
            case PrimitiveTypeTag::BOOL: return "Bool";
            case PrimitiveTypeTag::STRING: return "String";
            case PrimitiveTypeTag::NONE: break;
            }
            return nullptr;
        }
    }

    std::optional<Value> ReflectedValues::boxed(const Value& v, const std::shared_ptr<environment::Environment>& env)
    {
        const char* boxClass = boxClassOf(CallBoundary::rawTag(v));
        if (!boxClass || !env || !env->findClass(boxClass)) return std::nullopt;
        return vm::runtime::utils::autoBoxPrimitive(v, env);
    }

    const ClassDefinition* ReflectedValues::classOf(const Value& v)
    {
        if (isObject(v) || isStackObject(v))
        {
            auto* instance = asObjectInstanceRaw(v);
            return instance ? instance->getClassDefinitionRaw() : nullptr;
        }
        if (isValueObject(v))
        {
            const auto& object = asValueObject(v);
            return object ? object->getClassDefinition().get() : nullptr;
        }
        return nullptr;
    }

    std::string ReflectedValues::typeNameOf(const Value& v)
    {
        if (isNullType(v) || isVoid(v)) return "null";
        if (isInt(v)) return "int";
        if (isFloat(v)) return "float";
        if (isBool(v)) return "bool";
        if (isAnyString(v)) return "string";
        if (isLambda(v)) return "lambda";
        if (const ClassDefinition* classDef = classOf(v)) return classDef->getName();
        if (isNativeArray(v) || isFlatMultiArray(v) || isSparseMultiArray(v) || isFlatMultiObjectArray(v))
        {
            return "array";
        }
        if (isAnyPromise(v)) return "Promise";
        return "value";
    }

    bool ReflectedValues::isSameOrSubclass(const ClassDefinition& cls, const ClassDefinition& ancestor)
    {
        std::shared_ptr<ClassDefinition> parent;
        const ClassDefinition* level = &cls;
        for (int depth = 0; level && depth < MAX_CHAIN; ++depth)
        {
            if (level == &ancestor) return true;
            parent = level->getParentClass();
            level = parent.get();
        }
        return false;
    }
}

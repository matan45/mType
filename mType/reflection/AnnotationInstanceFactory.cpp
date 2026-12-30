#include "AnnotationInstanceFactory.hpp"
#include "../environment/registry/FieldDefinition.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../value/ObjectInstancePool.hpp"
#include "../value/NativeArray.hpp"
#include "../types/UnifiedType.hpp"
#include <vector>

namespace reflection
{
    using namespace runtimeTypes::klass;
    using ast::nodes::annotations::AnnotationValueType;
    using ast::nodes::annotations::TypedAnnotationValue;

    namespace
    {
        value::ValueType toValueType(AnnotationValueType t)
        {
            switch (t)
            {
            case AnnotationValueType::INT:         return value::ValueType::INT;
            case AnnotationValueType::FLOAT:       return value::ValueType::FLOAT;
            case AnnotationValueType::BOOL:        return value::ValueType::BOOL;
            case AnnotationValueType::STRING:      return value::ValueType::STRING;
            case AnnotationValueType::CLASS_REF:   return value::ValueType::OBJECT; // a Class mirror (MYT-554)
            case AnnotationValueType::CLASS_ARRAY: return value::ValueType::ARRAY;
            case AnnotationValueType::INT_ARRAY:   return value::ValueType::ARRAY;
            case AnnotationValueType::FLOAT_ARRAY: return value::ValueType::ARRAY;
            case AnnotationValueType::BOOL_ARRAY:  return value::ValueType::ARRAY;
            case AnnotationValueType::STRING_ARRAY:return value::ValueType::ARRAY;
            case AnnotationValueType::NULL_VALUE:  return value::ValueType::NULL_TYPE;
            }
            return value::ValueType::OBJECT;
        }

        template<typename T>
        value::Value makeNativeArray(const std::vector<T>& values, value::ValueType elementType)
        {
            auto result = std::make_shared<value::NativeArray>(values.size(), elementType);
            for (size_t i = 0; i < values.size(); ++i)
            {
                T item = values[i];
                result->set(i, item);
            }
            return result;
        }

        // MYT-554: the declared type of a synthetic field ("int", "Class[]", ...).
        ::types::UnifiedTypePtr toUnifiedType(AnnotationValueType t)
        {
            using ::types::UnifiedType;
            switch (t)
            {
            case AnnotationValueType::INT:          return UnifiedType::primitive(value::ValueType::INT);
            case AnnotationValueType::FLOAT:        return UnifiedType::primitive(value::ValueType::FLOAT);
            case AnnotationValueType::BOOL:         return UnifiedType::primitive(value::ValueType::BOOL);
            case AnnotationValueType::STRING:       return UnifiedType::primitive(value::ValueType::STRING);
            case AnnotationValueType::CLASS_REF:    return UnifiedType::classType("Class");
            case AnnotationValueType::CLASS_ARRAY:  return UnifiedType::arrayOf(UnifiedType::classType("Class"));
            case AnnotationValueType::INT_ARRAY:    return UnifiedType::arrayOf(toUnifiedType(AnnotationValueType::INT));
            case AnnotationValueType::FLOAT_ARRAY:  return UnifiedType::arrayOf(toUnifiedType(AnnotationValueType::FLOAT));
            case AnnotationValueType::BOOL_ARRAY:   return UnifiedType::arrayOf(toUnifiedType(AnnotationValueType::BOOL));
            case AnnotationValueType::STRING_ARRAY: return UnifiedType::arrayOf(toUnifiedType(AnnotationValueType::STRING));
            case AnnotationValueType::NULL_VALUE:   break;
            }
            return nullptr;
        }

        // A Class[] parameter as an array of Class mirrors.
        value::Value classArray(const std::vector<std::string>& names,
                                const AnnotationInstanceFactory::ClassResolver& resolveClass)
        {
            auto result = std::make_shared<value::NativeArray>(names.size(), value::ValueType::OBJECT, "Class");
            for (size_t i = 0; i < names.size(); ++i)
            {
                result->set(static_cast<int>(i), resolveClass(names[i]));
            }
            return result;
        }

        value::Value toRuntimeValue(const TypedAnnotationValue& v,
                                    const AnnotationInstanceFactory::ClassResolver& resolveClass)
        {
            switch (v.getType())
            {
            case AnnotationValueType::NULL_VALUE:  return std::monostate{};
            case AnnotationValueType::INT:         return v.asInt();
            case AnnotationValueType::FLOAT:       return v.asFloat();
            case AnnotationValueType::BOOL:        return v.asBool();
            case AnnotationValueType::STRING:      return v.asString();
            case AnnotationValueType::CLASS_REF:   return resolveClass(v.asClassRef());
            case AnnotationValueType::CLASS_ARRAY: return classArray(v.asClassArray(), resolveClass);
            case AnnotationValueType::INT_ARRAY:
                return makeNativeArray(v.asIntArray(), value::ValueType::INT);
            case AnnotationValueType::FLOAT_ARRAY:
                return makeNativeArray(v.asFloatArray(), value::ValueType::FLOAT);
            case AnnotationValueType::BOOL_ARRAY:
                return makeNativeArray(v.asBoolArray(), value::ValueType::BOOL);
            case AnnotationValueType::STRING_ARRAY:
                return makeNativeArray(v.asStringArray(), value::ValueType::STRING);
            }
            return std::monostate{};
        }
    }

    std::shared_ptr<ClassDefinition>
        AnnotationInstanceFactory::getOrCreateSyntheticClass(std::shared_ptr<AnnotationDefinition> def)
    {
        if (!def) return nullptr;
        if (auto cached = def->getSyntheticClass()) return cached;

        auto cls = std::make_shared<ClassDefinition>(def->getName());
        for (const auto& schema : def->getParams())
        {
            auto field = std::make_shared<FieldDefinition>(
                schema.name,
                toValueType(schema.declaredType),
                value::Value{},          // initial value
                /*static=*/false,
                /*final=*/true,
                ast::AccessModifier::PUBLIC);
            field->setUnifiedType(toUnifiedType(schema.declaredType));
            field->setDeclaredNullability(schema.nullable ? FieldNullability::Nullable : FieldNullability::NonNull);
            cls->addInstanceField(schema.name, field);
        }
        def->setSyntheticClass(cls);
        return cls;
    }

    std::shared_ptr<ObjectInstance>
        AnnotationInstanceFactory::buildInstance(
            std::shared_ptr<AnnotationDefinition> def,
            std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotation,
            const ClassResolver& resolveClass)
    {
        auto cls = getOrCreateSyntheticClass(def);
        if (!cls || !annotation) return nullptr;

        auto instance = value::ObjectInstancePool::getInstance().acquire(cls);
        for (const auto& schema : def->getParams())
        {
            const TypedAnnotationValue* value = annotation->getTypedParameter(schema.name);
            if (!value && schema.defaultValue.has_value())
            {
                value = &(*schema.defaultValue);
            }
            if (!value) continue;
            instance->setField(schema.name, toRuntimeValue(*value, resolveClass));
        }
        return instance;
    }
}

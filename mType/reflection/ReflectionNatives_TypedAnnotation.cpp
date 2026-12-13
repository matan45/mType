#include "ReflectionNatives.hpp"
#include <cstddef>
#include <cstdint>
#include "core/ReflectionContext.hpp"
#include "core/ReflectionErrors.hpp"
#include "AnnotationInstanceFactory.hpp"
#include "../value/NativeArray.hpp"
#include "../value/InternedString.hpp"
#include "../errors/RuntimeException.hpp"
#include "../environment/registry/FieldDefinition.hpp"
#include "../environment/registry/AnnotationDefinition.hpp"
#include "../ast/nodes/annotations/TypedAnnotationValue.hpp"
#include "../environment/Environment.hpp"
#include <sstream>
#include <vector>

namespace reflection
{
    using namespace value;
    using ast::nodes::annotations::AnnotationValueType;
    using ast::nodes::annotations::TypedAnnotationValue;

    namespace
    {
        const TypedAnnotationValue* fetchTypedParam(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args, const char* fn)
        {
            if (args.size() != 2)
                throw errors::RuntimeException(std::string(fn) + " requires 2 arguments");
            if (!isInt(args[0]))
                throw errors::RuntimeException(std::string(fn) + " requires annotationHandle:int");
            int64_t handle = asInt(args[0]);
            std::string key;
            // MYT-317: SSO-aware.
            if (isAnyString(args[1])) key = std::string(asStringView(args[1]));
            else throw errors::RuntimeException(std::string(fn) + " requires paramKey:string");

            auto info = ReflectionContext::of(userData, ctx).getAnnotation(handle);
            if (!info.annotation)
                throw errors::RuntimeException("Invalid annotation handle");
            return info.annotation->getTypedParameter(key);
        }

        // MYT-541: a missing parameter or one of another type is an
        // IllegalArgumentException (the key names no usable parameter).
        [[noreturn]] void badParam(environment::NativeContext& ctx, const std::string& message)
        {
            ReflectionErrors::raise(ctx.env, ReflectionErrors::Kind::IllegalArgument, message);
        }

        void requireType(environment::NativeContext& ctx, const TypedAnnotationValue* v, AnnotationValueType expected,
                         const char* fn, const char* expectedName)
        {
            if (!v) badParam(ctx, std::string(fn) + ": parameter not present");
            if (v->getType() != expected)
                badParam(ctx, std::string(fn) + ": parameter is not " + expectedName);
        }

        template<typename T>
        Value makeNativeArrayValue(const std::vector<T>& values, ValueType elementType)
        {
            auto result = std::make_shared<NativeArray>(values.size(), elementType);
            for (size_t i = 0; i < values.size(); ++i)
            {
                T item = values[i];
                result->set(i, item);
            }
            return result;
        }
    }

    Value ReflectionNatives::__reflect_getAnnotationInt(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationInt");
        requireType(ctx, v, AnnotationValueType::INT, "__reflect_getAnnotationInt", "int");
        return v->asInt();
    }

    Value ReflectionNatives::__reflect_getAnnotationFloat(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationFloat");
        if (!v) badParam(ctx, "__reflect_getAnnotationFloat: parameter not present");
        if (v->getType() == AnnotationValueType::FLOAT) return v->asFloat();
        // Forgiving widening — int annotation values are accepted as float.
        if (v->getType() == AnnotationValueType::INT) return static_cast<double>(v->asInt());
        badParam(ctx, "__reflect_getAnnotationFloat: parameter is not float");
    }

    Value ReflectionNatives::__reflect_getAnnotationBool(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationBool");
        requireType(ctx, v, AnnotationValueType::BOOL, "__reflect_getAnnotationBool", "bool");
        return v->asBool();
    }

    Value ReflectionNatives::__reflect_getAnnotationString(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationString");
        requireType(ctx, v, AnnotationValueType::STRING, "__reflect_getAnnotationString", "string");
        return v->asString();
    }

    Value ReflectionNatives::__reflect_getAnnotationClass(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationClass");
        requireType(ctx, v, AnnotationValueType::CLASS_REF, "__reflect_getAnnotationClass", "Class");
        return v->asClassRef();
    }

    Value ReflectionNatives::__reflect_getAnnotationClassArray(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationClassArray");
        if (!v) badParam(ctx, "__reflect_getAnnotationClassArray: parameter not present");
        std::vector<std::string> names;
        if (v->getType() == AnnotationValueType::CLASS_ARRAY) names = v->asClassArray();
        else if (v->getType() == AnnotationValueType::CLASS_REF) names.push_back(v->asClassRef());
        else badParam(ctx, "__reflect_getAnnotationClassArray: parameter is not Class[]");

        if (!ctx.env) throw errors::RuntimeException("ReflectionNatives: environment not initialized");
        auto reg = ctx.env->getClassRegistry();
        auto result = std::make_shared<NativeArray>(names.size(), ValueType::INT);
        for (size_t i = 0; i < names.size(); ++i)
        {
            auto def = reg->findClass(names[i]);
            if (!def) ReflectionErrors::raise(ctx.env, ReflectionErrors::Kind::ClassNotFound, "Annotation Class[] contains unknown class: " + names[i]);
            result->set(static_cast<int>(i), ReflectionContext::of(userData, ctx).getOrCreateClassHandle(def));
        }
        return result;
    }

    Value ReflectionNatives::__reflect_getAnnotationClassNames(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationClassNames");
        if (!v) badParam(ctx, "__reflect_getAnnotationClassNames: parameter not present");
        std::vector<std::string> names;
        if (v->getType() == AnnotationValueType::CLASS_ARRAY) names = v->asClassArray();
        else if (v->getType() == AnnotationValueType::CLASS_REF) names.push_back(v->asClassRef());
        else badParam(ctx, "__reflect_getAnnotationClassNames: parameter is not Class[]");
        return makeNativeArrayValue(names, ValueType::STRING);
    }

    Value ReflectionNatives::__reflect_getAnnotationIntArray(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationIntArray");
        requireType(ctx, v, AnnotationValueType::INT_ARRAY, "__reflect_getAnnotationIntArray", "int[]");
        return makeNativeArrayValue(v->asIntArray(), ValueType::INT);
    }

    Value ReflectionNatives::__reflect_getAnnotationFloatArray(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationFloatArray");
        if (!v) badParam(ctx, "__reflect_getAnnotationFloatArray: parameter not present");
        if (v->getType() == AnnotationValueType::FLOAT_ARRAY)
        {
            return makeNativeArrayValue(v->asFloatArray(), ValueType::FLOAT);
        }
        if (v->getType() == AnnotationValueType::INT_ARRAY)
        {
            std::vector<double> floats;
            for (int64_t i : v->asIntArray()) floats.push_back(static_cast<double>(i));
            return makeNativeArrayValue(floats, ValueType::FLOAT);
        }
        badParam(ctx, "__reflect_getAnnotationFloatArray: parameter is not float[]");
    }

    Value ReflectionNatives::__reflect_getAnnotationBoolArray(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationBoolArray");
        requireType(ctx, v, AnnotationValueType::BOOL_ARRAY, "__reflect_getAnnotationBoolArray", "bool[]");
        return makeNativeArrayValue(v->asBoolArray(), ValueType::BOOL);
    }

    Value ReflectionNatives::__reflect_getAnnotationStringArray(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_getAnnotationStringArray");
        requireType(ctx, v, AnnotationValueType::STRING_ARRAY, "__reflect_getAnnotationStringArray", "string[]");
        return makeNativeArrayValue(v->asStringArray(), ValueType::STRING);
    }

    Value ReflectionNatives::__reflect_isAnnotationParamNull(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        const auto* v = fetchTypedParam(userData, ctx, args, "__reflect_isAnnotationParamNull");
        // Null values in annotations are represented as missing or NULL_TYPE TypedAnnotationValue
        return v == nullptr || v->getType() == AnnotationValueType::NULL_VALUE;
    }

    Value ReflectionNatives::__reflect_getAnnotationObject(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_getAnnotationObject");
        int64_t targetHandle = extractInt(args[0], "__reflect_getAnnotationObject", "targetHandle");
        int64_t classHandle = extractInt(args[1], "__reflect_getAnnotationObject", "annotationClassHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto target = registry.getAnnotation(targetHandle);
        auto classDef = registry.getClass(classHandle);

        if (!target.annotation || !classDef)
        {
            throw errors::RuntimeException("Invalid handles for __reflect_getAnnotationObject");
        }

        if (!ctx.env) throw errors::RuntimeException("ReflectionNatives: environment not initialized");

        // Find the AnnotationDefinition matching the target annotation's name
        auto annDef = ctx.env->getAnnotationRegistry()->findAnnotation(target.annotationName);
        if (!annDef)
        {
            ReflectionErrors::raise(ctx.env, ReflectionErrors::Kind::ClassNotFound, "Annotation definition not found: " + target.annotationName);
        }

        auto inst = AnnotationInstanceFactory::buildInstance(annDef, target.annotation);
        if (!inst)
        {
            return std::monostate{};
        }
        return inst;
    }
}


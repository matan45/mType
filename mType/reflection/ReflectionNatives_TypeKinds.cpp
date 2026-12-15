#include "ReflectionNatives.hpp"
#include <cstdint>
#include <string>
#include "ReflectionTypeMirror.hpp"
#include "core/ReflectionContext.hpp"
#include "core/TypeMirrorFactory.hpp"
#include "../constants/StdlibContract.hpp"
#include "../environment/registry/NativeRegistry.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/ValueShim.hpp"

// MYT-544: the kind predicates and type relations of a Class mirror.
namespace reflection
{
    using namespace value;
    namespace box = constants::stdlib::box;

    namespace
    {
        using NativeFn = environment::registry::NativeFunctionSignature;

        // Null for a class handle; throws "Invalid class handle" for no handle.
        const TypeMirrorRecord* recordOrNull(ReflectionContext& registry, int64_t classHandle)
        {
            if (registry.getClass(classHandle)) return nullptr;
            return &type_mirror::recordOf(registry, classHandle);
        }

        bool isKind(ReflectionContext& registry, int64_t classHandle, TypeMirrorKind kind)
        {
            const TypeMirrorRecord* record = recordOrNull(registry, classHandle);
            return record && record->kind == kind;
        }

        // The box of a primitive name, or nullptr.
        const char* boxOf(const std::string& primitive)
        {
            if (primitive == "int") return box::INT;
            if (primitive == "float") return box::FLOAT;
            if (primitive == "bool") return box::BOOL;
            if (primitive == "string") return box::STRING;
            return nullptr;
        }
    }

    Value ReflectionNatives::__reflect_isPrimitive(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_isPrimitive");
        const int64_t classHandle = extractInt(args[0], "__reflect_isPrimitive", "classHandle");
        // MYT-547: the lambda mirror shares the Primitive kind but is not one.
        const TypeMirrorRecord* record = recordOrNull(ReflectionContext::of(userData, ctx), classHandle);
        return record != nullptr && record->kind == TypeMirrorKind::Primitive && !type_mirror::isLambda(*record);
    }

    Value ReflectionNatives::__reflect_isTypeParameter(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_isTypeParameter");
        const int64_t classHandle = extractInt(args[0], "__reflect_isTypeParameter", "classHandle");
        return isKind(ReflectionContext::of(userData, ctx), classHandle, TypeMirrorKind::TypeParameter);
    }

    Value ReflectionNatives::__reflect_isValueClass(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_isValueClass");
        const int64_t classHandle = extractInt(args[0], "__reflect_isValueClass", "classHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        if (auto classDef = registry.getClass(classHandle))
        {
            return classDef->isValueClass();
        }
        type_mirror::recordOf(registry, classHandle);
        return false;
    }

    Value ReflectionNatives::__reflect_getBoxedType(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getBoxedType");
        const int64_t classHandle = extractInt(args[0], "__reflect_getBoxedType", "classHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        const TypeMirrorRecord* record = recordOrNull(registry, classHandle);
        const char* boxName = record && record->kind == TypeMirrorKind::Primitive ? boxOf(record->name) : nullptr;
        if (!boxName)
        {
            return static_cast<int64_t>(0);
        }
        // Raises ClassNotFoundException when lib/primitives is not loaded.
        return TypeMirrorFactory::forName(registry, ctx.env, boxName);
    }

    Value ReflectionNatives::__reflect_getUnboxedType(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getUnboxedType");
        const int64_t classHandle = extractInt(args[0], "__reflect_getUnboxedType", "classHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            type_mirror::recordOf(registry, classHandle);
            return static_cast<int64_t>(0);
        }
        for (const char* primitive : {"int", "float", "bool", "string"})
        {
            if (classDef->getName() == boxOf(primitive) && !registry.isClosedHandle(classHandle))
            {
                return TypeMirrorFactory::forName(registry, ctx.env, primitive);
            }
        }
        return static_cast<int64_t>(0);
    }

    Value ReflectionNatives::__reflect_getBounds(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getBounds");
        const int64_t classHandle = extractInt(args[0], "__reflect_getBounds", "classHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        recordOrNull(registry, classHandle);  // "Invalid class handle" for a non-handle
        return toHandleArray(TypeMirrorFactory::boundsOf(registry, classHandle, ctx.env));
    }

    Value ReflectionNatives::__reflect_getTypeParameterHandles(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getTypeParameterHandles");
        const int64_t classHandle = extractInt(args[0], "__reflect_getTypeParameterHandles", "classHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        recordOrNull(registry, classHandle);
        return toHandleArray(TypeMirrorFactory::typeParametersOf(registry, classHandle));
    }

    void ReflectionNatives::registerTypeKindNatives(environment::registry::NativeRegistry& registry, void* context)
    {
        auto add = [&](const char* name, NativeFn fn) { registry.registerNativeFunction(name, { context, fn }); };
        add("__reflect_isPrimitive", __reflect_isPrimitive);
        add("__reflect_isValueClass", __reflect_isValueClass);
        add("__reflect_isTypeParameter", __reflect_isTypeParameter);
        add("__reflect_getBoxedType", __reflect_getBoxedType);
        add("__reflect_getUnboxedType", __reflect_getUnboxedType);
        add("__reflect_getBounds", __reflect_getBounds);
        add("__reflect_getTypeParameterHandles", __reflect_getTypeParameterHandles);
    }
}

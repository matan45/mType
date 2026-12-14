#include "ReflectionNatives.hpp"
#include <cstddef>
#include <cstdint>
#include "ReflectionTypeMirror.hpp"
#include "core/ReflectionContext.hpp"
#include "core/TypeMirrorFactory.hpp"
#include "../errors/RuntimeException.hpp"
#include "../types/UnifiedType.hpp"
#include "../value/InternedString.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ValueShim.hpp"

namespace reflection
{
    using namespace value;
    using namespace runtimeTypes::klass;

    namespace
    {
        using AnnotationList = std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>>;

        // MYT-544: the annotations of a class or interface handle.
        AnnotationList annotationsOf(ReflectionContext& registry, int64_t classHandle)
        {
            if (auto classDef = registry.getClass(classHandle))
            {
                return classDef->getAnnotations();
            }
            return type_mirror::annotations(registry, classHandle);
        }

        std::shared_ptr<ast::nodes::annotations::AnnotationNode> annotationOf(ReflectionContext& registry,
                                                                              int64_t classHandle,
                                                                              const std::string& name)
        {
            for (const auto& annotation : annotationsOf(registry, classHandle))
            {
                if (annotation && annotation->getName() == name) return annotation;
            }
            return nullptr;
        }
    }

    Value ReflectionNatives::__reflect_getInterfaces(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getInterfaces");
        int64_t classHandle = extractInt(args[0], "__reflect_getInterfaces", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            // MYT-544: an interface's are the ones it extends.
            return type_mirror::stringArray(type_mirror::interfaceNames(registry, classHandle));
        }
        return type_mirror::stringArray(classDef->getImplementedInterfaces());
    }

    Value ReflectionNatives::__reflect_isGenericClass(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isGenericClass");
        int64_t classHandle = extractInt(args[0], "__reflect_isGenericClass", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            return type_mirror::isGeneric(registry, classHandle);
        }

        return classDef->isGeneric();
    }

    Value ReflectionNatives::__reflect_getTypeParameters(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getTypeParameters");
        int64_t classHandle = extractInt(args[0], "__reflect_getTypeParameters", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            return type_mirror::stringArray(type_mirror::typeParameterNames(registry, classHandle));
        }

        std::vector<std::string> names;
        for (const auto& param : classDef->getGenericParameters())
        {
            names.push_back(param.name);
        }
        return type_mirror::stringArray(names);
    }

    Value ReflectionNatives::__reflect_getTypeArguments(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getTypeArguments");
        int64_t classHandle = extractInt(args[0], "__reflect_getTypeArguments", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            return toHandleArray(type_mirror::typeArguments(registry, classHandle, ctx.env));
        }

        // Open template handles and non-generic classes return an empty array.
        auto reified = registry.getReifiedType(classHandle);
        std::vector<int64_t> handles;
        if (!reified)
        {
            return toHandleArray(handles);
        }
        const std::vector<::types::UnifiedTypePtr> typeArgs = reified->getTypeArguments();
        for (const auto& arg : typeArgs)
        {
            if (!arg)
            {
                throw errors::RuntimeException("Invalid null type argument in reified type");
            }
            // MYT-600 / MYT-544: an array, interface or nested closed form gets
            // its own mirror (TypeMirrorFactory::handleFor).
            handles.push_back(TypeMirrorFactory::handleFor(registry, arg, ctx.env));
        }
        return toHandleArray(handles);
    }

    Value ReflectionNatives::__reflect_isClosed(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isClosed");
        int64_t classHandle = extractInt(args[0], "__reflect_isClosed", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        if (!registry.getClass(classHandle))
        {
            return type_mirror::isClosed(registry, classHandle);
        }

        // MYT-599: answered from the reified type alone, so a closed handle with
        // an array argument (Box<Num[]>) is closed without minting argument handles.
        auto reified = registry.getReifiedType(classHandle);
        return reified != nullptr && !reified->getTypeArguments().empty();
    }

    Value ReflectionNatives::__reflect_getClassModifiers(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getClassModifiers");
        int64_t classHandle = extractInt(args[0], "__reflect_getClassModifiers", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            return type_mirror::modifiers(registry, classHandle);
        }

        return classDef->getModifierFlags();
    }

    Value ReflectionNatives::__reflect_getName(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getName");
        int64_t classHandle = extractInt(args[0], "__reflect_getName", "classHandle");

        // Closed-form handles render the parameterized canonical string
        // (e.g. "Box<Int>"), array handles "Num[]", open handles the raw name.
        return ReflectionContext::of(userData, ctx).canonicalClassName(classHandle);
    }

    Value ReflectionNatives::__reflect_getRawName(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getRawName");
        int64_t classHandle = extractInt(args[0], "__reflect_getRawName", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            return type_mirror::rawName(registry, classHandle);
        }

        // Raw name ALWAYS comes from the ClassDefinition, never rendered with
        // type arguments — matches ValueObject::getClassName().
        return classDef->getName();
    }

    Value ReflectionNatives::__reflect_getClassAnnotations(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getClassAnnotations");
        int64_t classHandle = extractInt(args[0], "__reflect_getClassAnnotations", "classHandle");

        auto& handleRegistry = ReflectionContext::of(userData, ctx);
        std::vector<int64_t> annotationHandles;
        for (const auto& annotation : annotationsOf(handleRegistry, classHandle))
        {
            annotationHandles.push_back(handleRegistry.registerAnnotation(annotation, annotation->getName(), classHandle));
        }
        return toHandleArray(annotationHandles);
    }

    Value ReflectionNatives::__reflect_getClassAnnotation(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_getClassAnnotation");
        int64_t classHandle = extractInt(args[0], "__reflect_getClassAnnotation", "classHandle");
        std::string annotationName = extractString(args[1], "__reflect_getClassAnnotation", "annotationName");

        auto& handleRegistry = ReflectionContext::of(userData, ctx);
        auto annotation = annotationOf(handleRegistry, classHandle, annotationName);
        if (!annotation)
        {
            return static_cast<int>(0);
        }

        int64_t handle = handleRegistry.registerAnnotation(annotation, annotationName, classHandle);
        return static_cast<int64_t>(handle);
    }

    Value ReflectionNatives::__reflect_hasClassAnnotation(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_hasClassAnnotation");
        int64_t classHandle = extractInt(args[0], "__reflect_hasClassAnnotation", "classHandle");
        std::string annotationName = extractString(args[1], "__reflect_hasClassAnnotation", "annotationName");

        return annotationOf(ReflectionContext::of(userData, ctx), classHandle, annotationName) != nullptr;
    }

    Value ReflectionNatives::__reflect_isArray(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_isArray");
        int64_t classHandle = extractInt(args[0], "__reflect_isArray", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        if (registry.getClass(classHandle))
        {
            return false;
        }
        return type_mirror::recordOf(registry, classHandle).kind == TypeMirrorKind::Array;
    }

    Value ReflectionNatives::__reflect_getComponentType(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getComponentType");
        int64_t classHandle = extractInt(args[0], "__reflect_getComponentType", "classHandle");

        auto& registry = ReflectionContext::of(userData, ctx);
        if (registry.getClass(classHandle))
        {
            return 0;  // not an array: Class.getComponentType() returns null
        }
        // MYT-544: `int[]`'s component is the `int` mirror.
        return static_cast<int64_t>(type_mirror::componentType(registry, classHandle, ctx.env));
    }
}

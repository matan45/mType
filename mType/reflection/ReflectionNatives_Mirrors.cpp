#include "ReflectionNatives.hpp"
#include "core/ClassMirrors.hpp"
#include "core/FieldAccessor.hpp"
#include "core/ReflectionContext.hpp"
#include "../environment/registry/NativeRegistry.hpp"
#include "../errors/NullPointerException.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/ObjectInstance.hpp"
#include "../vm/runtime/utils/ErrorLocationHelper.hpp"
#include "../vm/runtime/utils/NullCheckUtils.hpp"

namespace reflection
{
    using namespace value;

    namespace
    {
        using NativeFn = environment::registry::NativeFunctionSignature;

        // The canonical mirror of the id `Base` returns; 0 (a miss) is null.
        template<NativeFn Base>
        Value mirrorOne(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
        {
            const Value id = Base(userData, ctx, args);
            return ReflectionContext::of(userData, ctx).mirrorOrNull(ctx.env, id);
        }

        // The canonical mirrors of the int[] of ids `Base` returns, as a T[].
        template<NativeFn Base, HandleType Kind>
        Value mirrorMany(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
        {
            const Value ids = Base(userData, ctx, args);
            return ReflectionContext::of(userData, ctx).mirrorArray(ctx.env, ids, Kind);
        }

        // MYT-659: a compiled `m.invoke(...)` (Field.get / set,
        // Constructor.newInstance) calls the native with the receiver as its
        // mirror argument and no method dispatch, so a null receiver arrives
        // here. It raises what the method call raised: the script's
        // NullPointerException with the same text.
        void requireReceiver(environment::NativeContext& ctx, const Value& mirror, const char* method)
        {
            if (vm::runtime::utils::isNullValue(mirror))
            {
                vm::runtime::utils::ErrorLocationHelper::throwUserException(
                    ctx.env, "NullPointerException", vm::runtime::utils::nullReceiverCallMessage(method));
            }
        }
    }

    void ReflectionNatives::registerMirrorNatives(environment::registry::NativeRegistry& registry, void* context)
    {
        using HT = HandleType;
        auto add = [&](const char* name, NativeFn fn) { registry.registerNativeFunction(name, { context, fn }); };

        add("__reflect_forNameMirror", mirrorOne<&__reflect_forName>);
        add("__reflect_getSuperclassMirror", mirrorOne<&__reflect_getSuperclass>);
        add("__reflect_getComponentTypeMirror", mirrorOne<&__reflect_getComponentType>);
        add("__reflect_getTypeArgumentsMirror", mirrorMany<&__reflect_getTypeArguments, HT::CLASS>);
        // MYT-544: type kinds.
        add("__reflect_getBoxedTypeMirror", mirrorOne<&__reflect_getBoxedType>);
        add("__reflect_getUnboxedTypeMirror", mirrorOne<&__reflect_getUnboxedType>);
        add("__reflect_getBoundsMirror", mirrorMany<&__reflect_getBounds, HT::CLASS>);
        add("__reflect_getTypeParametersMirror", mirrorMany<&__reflect_getTypeParameterHandles, HT::CLASS>);
        // MYT-546: member types and declaring classes as Class.
        add("__reflect_getInterfacesMirror", mirrorMany<&__reflect_getInterfaceHandles, HT::CLASS>);
        // MYT-656: the supertypes through the receiver's type arguments.
        add("__reflect_getGenericSuperclassMirror", mirrorOne<&__reflect_getGenericSuperclass>);
        add("__reflect_getGenericInterfacesMirror", mirrorMany<&__reflect_getGenericInterfaceHandles, HT::CLASS>);
        add("__reflect_getFieldTypeMirror", mirrorOne<&__reflect_getFieldTypeHandle>);
        add("__reflect_getMethodReturnTypeMirror", mirrorOne<&__reflect_getMethodReturnTypeHandle>);
        add("__reflect_getMethodParamTypesMirror", mirrorMany<&__reflect_getMethodParamTypeHandles, HT::CLASS>);
        add("__reflect_getConstructorParamTypesMirror",
            mirrorMany<&__reflect_getConstructorParamTypeHandles, HT::CLASS>);
        add("__reflect_getMethodTypeParametersMirror",
            mirrorMany<&__reflect_getMethodTypeParameterHandles, HT::CLASS>);
        add("__reflect_getFieldDeclaringClassMirror", mirrorOne<&__reflect_getFieldDeclaringClass>);
        add("__reflect_getMethodDeclaringClassMirror", mirrorOne<&__reflect_getMethodDeclaringClass>);
        add("__reflect_getConstructorDeclaringClassMirror", mirrorOne<&__reflect_getConstructorDeclaringClass>);

        add("__reflect_getFieldMirror", mirrorOne<&__reflect_getField>);
        add("__reflect_getFieldsMirror", mirrorMany<&__reflect_getFields, HT::FIELD>);
        add("__reflect_getMethodByArityMirror", mirrorOne<&__reflect_getMethodByArity>);
        add("__reflect_getMethodMirror", mirrorOne<&__reflect_getMethod>);  // MYT-550: by types
        add("__reflect_getMethodsMirror", mirrorMany<&__reflect_getMethods, HT::METHOD>);
        add("__reflect_getConstructorByArityMirror", mirrorOne<&__reflect_getConstructorByArity>);
        add("__reflect_getConstructorMirror", mirrorOne<&__reflect_getConstructor>);  // MYT-551: by types
        add("__reflect_getConstructorsMirror", mirrorMany<&__reflect_getConstructors, HT::CONSTRUCTOR>);

        add("__reflect_getClassAnnotationMirror", mirrorOne<&__reflect_getClassAnnotation>);
        add("__reflect_getClassAnnotationsMirror", mirrorMany<&__reflect_getClassAnnotations, HT::ANNOTATION>);
        add("__reflect_getFieldAnnotationMirror", mirrorOne<&__reflect_getFieldAnnotation>);
        add("__reflect_getMethodAnnotationMirror", mirrorOne<&__reflect_getMethodAnnotation>);
        add("__reflect_getConstructorAnnotationMirror", mirrorOne<&__reflect_getConstructorAnnotation>);
        add("__reflect_getConstructorAnnotationsMirror",
            mirrorMany<&__reflect_getConstructorAnnotations, HT::ANNOTATION>);
        add("__reflect_getAnnotationMetaMirror", mirrorOne<&__reflect_getAnnotationMeta>);
        // MYT-554: the annotation surface on every target, @Inherited, class values.
        add("__reflect_getFieldAnnotationsMirror", mirrorMany<&__reflect_getFieldAnnotations, HT::ANNOTATION>);
        add("__reflect_getMethodAnnotationsMirror", mirrorMany<&__reflect_getMethodAnnotations, HT::ANNOTATION>);
        add("__reflect_getDeclaredClassAnnotationMirror", mirrorOne<&__reflect_getDeclaredClassAnnotation>);
        add("__reflect_getDeclaredClassAnnotationsMirror",
            mirrorMany<&__reflect_getDeclaredClassAnnotations, HT::ANNOTATION>);
        add("__reflect_getAnnotationClassValueMirror", mirrorOne<&__reflect_getAnnotationClassValue>);
        add("__reflect_getAnnotationClassValuesMirror", mirrorMany<&__reflect_getAnnotationClassArray, HT::CLASS>);
        add("__reflect_getMethodParameterAnnotationMirror", mirrorOne<&__reflect_getMethodParameterAnnotation>);
        add("__reflect_getMethodParameterAnnotationsMirror",
            mirrorMany<&__reflect_getMethodParameterAnnotations, HT::ANNOTATION>);
        add("__reflect_getConstructorParameterAnnotationMirror",
            mirrorOne<&__reflect_getConstructorParameterAnnotation>);
        add("__reflect_getConstructorParameterAnnotationsMirror",
            mirrorMany<&__reflect_getConstructorParameterAnnotations, HT::ANNOTATION>);

        add("__reflect_fieldGet", __reflect_fieldGet);
        add("__reflect_fieldSet", __reflect_fieldSet);
        add("__reflect_methodInvoke", __reflect_methodInvoke);
        add("__reflect_constructorNewInstance", __reflect_constructorNewInstance);
        add("__reflect_getClassMirror", __reflect_getClassMirror);  // MYT-547
    }

    Value ReflectionNatives::__reflect_getClassMirror(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__reflect_getClassMirror");
        if (isNullType(args[0]) || isVoid(args[0]))
        {
            // The compiler rejects a call on a nullable receiver and `x?.getClass()`
            // skips the call on null; a null that still gets here is reported
            // like a method call on null.
            throw errors::NullPointerException("Cannot call method 'getClass' on null object");
        }
        auto& context = ReflectionContext::of(userData, ctx);
        return context.mirrorOf(ctx.env, ClassMirrors::handleOfValue(context, ctx.env, args[0]));
    }

    Value ReflectionNatives::__reflect_fieldGet(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_fieldGet");
        requireReceiver(ctx, args[0], "get");
        auto& registry = ReflectionContext::of(userData, ctx);
        const auto field = registry.resolveMirror(ctx.env, args[0], HandleType::FIELD);
        // MYT-553: null receiver for a static field; every check in FieldAccessor.
        return FieldAccessor::read(ctx, registry, *registry.getFieldInfo(field.handle), args[1], field.accessible);
    }

    Value ReflectionNatives::__reflect_fieldSet(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__reflect_fieldSet");
        requireReceiver(ctx, args[0], "set");
        auto& registry = ReflectionContext::of(userData, ctx);
        const auto field = registry.resolveMirror(ctx.env, args[0], HandleType::FIELD);
        FieldAccessor::write(ctx, registry, *registry.getFieldInfo(field.handle), args[1], args[2], field.accessible);
        return std::monostate{};
    }

    Value ReflectionNatives::__reflect_methodInvoke(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__reflect_methodInvoke");
        requireReceiver(ctx, args[0], "invoke");
        auto& registry = ReflectionContext::of(userData, ctx);
        const auto method = registry.resolveMirror(ctx.env, args[0], HandleType::METHOD);
        // MYT-550: the binder checks the receiver (null runs a static method).
        return invokeChecked(ctx, registry, *registry.getMethodInfo(method.handle), method.handle, args[1], args[2],
                             method.accessible, "__reflect_methodInvoke");
    }

    Value ReflectionNatives::__reflect_constructorNewInstance(void* userData, environment::NativeContext& ctx, std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__reflect_constructorNewInstance");
        requireReceiver(ctx, args[0], "newInstance");
        auto& registry = ReflectionContext::of(userData, ctx);
        const auto ctor = registry.resolveMirror(ctx.env, args[0], HandleType::CONSTRUCTOR);
        return constructChecked(ctx, registry, *registry.getConstructorInfo(ctor.handle), args[1], ctor.accessible,
                                "__reflect_constructorNewInstance");
    }
}

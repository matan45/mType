#include "ReflectionNatives.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "ReflectionTypeMirror.hpp"
#include "core/MemberTypes.hpp"
#include "core/ReflectionContext.hpp"
#include "core/TypeMirrorFactory.hpp"
#include "../environment/registry/NativeRegistry.hpp"
#include "../errors/RuntimeException.hpp"
#include "../types/RecordedType.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ValueShim.hpp"

// MYT-546: member types as Class handles (the lib wraps them into Class
// mirrors), their nullability, a method's own type parameters, and the
// interfaces of a class as Class handles. Each type is read in its member's
// scope (TypeScope), so `T` is the type parameter, not a class named T.
// MYT-558: a member of a closed view reports its type arguments (Box<Int>'s
// `T` field is Int).
namespace reflection
{
    using namespace value;

    namespace
    {
        using NativeFn = environment::registry::NativeFunctionSignature;
        using EnvPtr = std::shared_ptr<environment::Environment>;

        const FieldMirror& fieldOf(ReflectionContext& registry, int64_t handle)
        {
            const FieldMirror* record = registry.getFieldInfo(handle);
            if (!record || !record->field) throw errors::RuntimeException("Invalid field handle");
            return *record;
        }

        const MethodMirror& methodOf(ReflectionContext& registry, int64_t handle)
        {
            const MethodMirror* record = registry.getMethodInfo(handle);
            if (!record || !record->method) throw errors::RuntimeException("Invalid method handle");
            return *record;
        }

        const ConstructorMirror& constructorOf(ReflectionContext& registry, int64_t handle)
        {
            const ConstructorMirror* record = registry.getConstructorInfo(handle);
            if (!record || !record->constructor) throw errors::RuntimeException("Invalid constructor handle");
            return *record;
        }

        TypeScope ownerScope(int64_t openDeclaring, const TypeScope::Arguments* arguments = nullptr)
        {
            TypeScope scope;
            scope.ownerHandle = openDeclaring;
            scope.arguments = arguments;
            return scope;
        }

        // MYT-558: a member's types are read in its open declarer's scope
        // with its declaring view's type arguments (T of Box<Int> is Int);
        // a method's own type parameters are declared by its open mirror.
        TypeScope methodScope(ReflectionContext& registry, const MethodMirror& method,
                              const TypeScope::Arguments* arguments)
        {
            TypeScope scope = ownerScope(method.openDeclaringClass, arguments);
            scope.method = method.method.get();
            scope.methodHandle = registry.canonicalMethodId(method);
            return scope;
        }

        std::vector<int64_t> handlesOf(ReflectionContext& registry, const std::vector<MemberTypes::TypePtr>& types,
                                       const EnvPtr& env, const TypeScope& scope)
        {
            std::vector<int64_t> handles;
            for (const auto& type : types)
            {
                handles.push_back(MemberTypes::handleOf(registry, type, env, scope));
            }
            return handles;
        }

        Value boolArray(const std::vector<bool>& flags)
        {
            auto result = std::make_shared<NativeArray>(flags.size(), ValueType::BOOL);
            for (size_t i = 0; i < flags.size(); ++i)
            {
                result->set(static_cast<int>(i), static_cast<bool>(flags[i]));
            }
            return result;
        }

        // The declared interfaces ("List<E>") of a class or interface handle, as
        // handles. MYT-656: read with `arguments`, the receiver's type
        // arguments (getGenericInterfaces); null erases (getInterfaces).
        std::vector<int64_t> interfaceHandles(ReflectionContext& registry, int64_t classHandle, const EnvPtr& env,
                                              const TypeScope::Arguments* arguments = nullptr)
        {
            std::vector<std::string> spellings;
            int64_t owner = classHandle;
            if (auto classDef = registry.getClass(classHandle))
            {
                spellings = classDef->getImplementedInterfaces();
                owner = registry.getOrCreateClassHandle(classDef);  // a closed handle's open class
            }
            else
            {
                spellings = type_mirror::interfaceNames(registry, classHandle);
                if (const TypeMirrorRecord* record = registry.typeMirror(classHandle)) owner = record->openHandle;
            }
            std::vector<int64_t> handles;
            for (const auto& spelling : spellings)
            {
                handles.push_back(MemberTypes::supertypeHandle(registry, spelling, owner, env, arguments));
            }
            return handles;
        }
    }

    Value ReflectionNatives::__reflect_getFieldTypeHandle(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getFieldTypeHandle");
        const int64_t handle = extractInt(args[0], "__reflect_getFieldTypeHandle", "fieldHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        const FieldMirror& field = fieldOf(registry, handle);
        const TypeScope::Arguments arguments = registry.typeArgumentsOf(field.declaringClass);
        return MemberTypes::handleOf(registry, MemberTypes::fieldType(*field.field), ctx.env,
                                     ownerScope(field.openDeclaringClass, &arguments));
    }

    Value ReflectionNatives::__reflect_isFieldNullable(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_isFieldNullable");
        const int64_t handle = extractInt(args[0], "__reflect_isFieldNullable", "fieldHandle");
        return MemberTypes::fieldNullable(*fieldOf(ReflectionContext::of(userData, ctx), handle).field);
    }

    Value ReflectionNatives::__reflect_getMethodReturnTypeHandle(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodReturnTypeHandle");
        const int64_t handle = extractInt(args[0], "__reflect_getMethodReturnTypeHandle", "methodHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        const MethodMirror& method = methodOf(registry, handle);
        const TypeScope::Arguments arguments = registry.typeArgumentsOf(method.declaringClass);
        return MemberTypes::handleOf(registry, MemberTypes::returnType(*method.method), ctx.env,
                                     methodScope(registry, method, &arguments));
    }

    Value ReflectionNatives::__reflect_isMethodReturnNullable(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_isMethodReturnNullable");
        const int64_t handle = extractInt(args[0], "__reflect_isMethodReturnNullable", "methodHandle");
        return methodOf(ReflectionContext::of(userData, ctx), handle).method->isReturnNullable();
    }

    Value ReflectionNatives::__reflect_getMethodParamTypeHandles(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodParamTypeHandles");
        const int64_t handle = extractInt(args[0], "__reflect_getMethodParamTypeHandles", "methodHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        const MethodMirror& method = methodOf(registry, handle);
        const auto types = MemberTypes::parameterTypes(*method.method);
        const TypeScope::Arguments arguments = registry.typeArgumentsOf(method.declaringClass);
        return toHandleArray(handlesOf(registry, types, ctx.env, methodScope(registry, method, &arguments)));
    }

    Value ReflectionNatives::__reflect_getMethodParamNullability(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodParamNullability");
        const int64_t handle = extractInt(args[0], "__reflect_getMethodParamNullability", "methodHandle");
        return boolArray(MemberTypes::parameterNullable(*methodOf(ReflectionContext::of(userData, ctx), handle).method));
    }

    Value ReflectionNatives::__reflect_getConstructorParamTypeHandles(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getConstructorParamTypeHandles");
        const int64_t handle = extractInt(args[0], "__reflect_getConstructorParamTypeHandles", "ctorHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        const ConstructorMirror& ctor = constructorOf(registry, handle);
        const auto types = MemberTypes::parameterTypes(*ctor.constructor);
        const TypeScope::Arguments arguments = registry.typeArgumentsOf(ctor.declaringClass);
        return toHandleArray(handlesOf(registry, types, ctx.env, ownerScope(ctor.openDeclaringClass, &arguments)));
    }

    Value ReflectionNatives::__reflect_getConstructorParamNullability(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getConstructorParamNullability");
        const int64_t handle = extractInt(args[0], "__reflect_getConstructorParamNullability", "ctorHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        return boolArray(MemberTypes::parameterNullable(*constructorOf(registry, handle).constructor));
    }

    Value ReflectionNatives::__reflect_getMethodTypeParameterHandles(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodTypeParameterHandles");
        const int64_t handle = extractInt(args[0], "__reflect_getMethodTypeParameterHandles", "methodHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        const MethodMirror& method = methodOf(registry, handle);
        const TypeScope scope = methodScope(registry, method, nullptr);
        std::vector<int64_t> handles;
        for (const auto& param : method.method->getGenericTypeParameters())
        {
            handles.push_back(TypeMirrorFactory::typeParameterIn(registry, param.name, scope));
        }
        return toHandleArray(handles);
    }

    Value ReflectionNatives::__reflect_getMethodTypeParameterNames(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getMethodTypeParameterNames");
        const int64_t handle = extractInt(args[0], "__reflect_getMethodTypeParameterNames", "methodHandle");
        std::vector<std::string> names;
        for (const auto& param : methodOf(ReflectionContext::of(userData, ctx), handle).method->getGenericTypeParameters())
        {
            names.push_back(param.name);
        }
        return type_mirror::stringArray(names);
    }

    Value ReflectionNatives::__reflect_getInterfaceHandles(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getInterfaceHandles");
        const int64_t classHandle = extractInt(args[0], "__reflect_getInterfaceHandles", "classHandle");
        return toHandleArray(interfaceHandles(ReflectionContext::of(userData, ctx), classHandle, ctx.env));
    }

    // MYT-656: Java's getGenericSuperclass. The declared superclass read
    // through the receiver's type arguments: `Sub extends Base<String>` gives
    // the closed Base<String>, ArrayList<String> gives AbstractList<String>;
    // one that still names a type parameter is erased to the raw class.
    Value ReflectionNatives::__reflect_getGenericSuperclass(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getGenericSuperclass");
        const int64_t classHandle = extractInt(args[0], "__reflect_getGenericSuperclass", "classHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        auto classDef = registry.getClass(classHandle);
        if (!classDef)
        {
            return static_cast<int64_t>(type_mirror::superclass(registry, classHandle, ctx.env));
        }
        auto parent = classDef->getParentClass();
        if (!parent)
        {
            return static_cast<int64_t>(0);
        }
        const std::string& spelling = classDef->getParentClassName();
        if (spelling.find('<') == std::string::npos)
        {
            return registry.getOrCreateClassHandle(parent);  // the same object as getSuperclass()
        }
        const TypeScope::Arguments arguments = registry.typeArgumentsOf(classHandle);
        return MemberTypes::supertypeHandle(registry, spelling, registry.getOrCreateClassHandle(classDef), ctx.env,
                                            &arguments);
    }

    // MYT-656: Java's getGenericInterfaces (List<String> for ArrayList<String>).
    Value ReflectionNatives::__reflect_getGenericInterfaceHandles(void* userData, environment::NativeContext& ctx, std::span<const Value> args)
    {
        validateArgCount(args, 1, "__reflect_getGenericInterfaceHandles");
        const int64_t classHandle = extractInt(args[0], "__reflect_getGenericInterfaceHandles", "classHandle");
        auto& registry = ReflectionContext::of(userData, ctx);
        const TypeScope::Arguments arguments = registry.typeArgumentsOf(classHandle);
        return toHandleArray(interfaceHandles(registry, classHandle, ctx.env, &arguments));
    }

    void ReflectionNatives::registerMemberTypeNatives(environment::registry::NativeRegistry& registry, void* context)
    {
        auto add = [&](const char* name, NativeFn fn) { registry.registerNativeFunction(name, { context, fn }); };
        add("__reflect_isFieldNullable", __reflect_isFieldNullable);
        add("__reflect_isMethodReturnNullable", __reflect_isMethodReturnNullable);
        add("__reflect_getMethodParamNullability", __reflect_getMethodParamNullability);
        add("__reflect_getConstructorParamNullability", __reflect_getConstructorParamNullability);
        add("__reflect_getMethodTypeParameterNames", __reflect_getMethodTypeParameterNames);
    }
}

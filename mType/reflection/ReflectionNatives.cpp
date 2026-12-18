#include "ReflectionNatives.hpp"
#include <cstddef>
#include <cstdint>
#include "core/ReflectionContext.hpp"
#include "core/ReflectionErrors.hpp"
#include "../environment/Environment.hpp"
#include "../environment/registry/ClassRegistry.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/ObjectInstance.hpp"
#include "../value/NativeArray.hpp"
#include "../value/InternedString.hpp"
#include "../value/ValueShim.hpp"
#include "../vm/runtime/VirtualMachine.hpp"

namespace reflection
{
    using namespace value;
    using namespace runtimeTypes::klass;

    void ReflectionNatives::registerAll(std::shared_ptr<environment::Environment> env)
    {
        // MYT-540: one ReflectionContext per Environment, handed to every
        // native as its userData. Idempotent: a second call (EnvironmentBuilder
        // and ScriptInterpreter both register) finds the installed context and
        // registers the same delegates again.
        void* const context = &ReflectionContext::install(*env);
        auto nativeRegistry = env->getNativeRegistry();

        // MYT-555: the reflection ABI stamp (lib/reflect checks it before main).
        nativeRegistry->registerNativeFunction("__reflect_abiVersion", { context, __reflect_abiVersion });

        // Class reflection
        nativeRegistry->registerNativeFunction("__reflect_getSimpleName", { context, __reflect_getSimpleName });
        nativeRegistry->registerNativeFunction("__reflect_getInterfaces", { context, __reflect_getInterfaces });
        nativeRegistry->registerNativeFunction("__reflect_isInterface", { context, __reflect_isInterface });
        nativeRegistry->registerNativeFunction("__reflect_isAbstract", { context, __reflect_isAbstract });
        nativeRegistry->registerNativeFunction("__reflect_isFinal", { context, __reflect_isFinal });
        nativeRegistry->registerNativeFunction("__reflect_isInstance", { context, __reflect_isInstance });
        nativeRegistry->registerNativeFunction("__reflect_isAssignableFrom", { context, __reflect_isAssignableFrom });
        nativeRegistry->registerNativeFunction("__reflect_newInstance", { context, __reflect_newInstance });
        nativeRegistry->registerNativeFunction("__reflect_isGenericClass", { context, __reflect_isGenericClass });
        nativeRegistry->registerNativeFunction("__reflect_getTypeParameters", { context, __reflect_getTypeParameters });
        nativeRegistry->registerNativeFunction("__reflect_isClosed", { context, __reflect_isClosed });
        nativeRegistry->registerNativeFunction("__reflect_isArray", { context, __reflect_isArray });
        nativeRegistry->registerNativeFunction("__reflect_getClassModifiers", { context, __reflect_getClassModifiers });
        nativeRegistry->registerNativeFunction("__reflect_getName", { context, __reflect_getName });
        nativeRegistry->registerNativeFunction("__reflect_getRawName", { context, __reflect_getRawName });

        // Field reflection
        nativeRegistry->registerNativeFunction("__reflect_getFieldType", { context, __reflect_getFieldType });
        nativeRegistry->registerNativeFunction("__reflect_getFieldModifiers", { context, __reflect_getFieldModifiers });

        // Method reflection
        nativeRegistry->registerNativeFunction("__reflect_getMethodReturnType", { context, __reflect_getMethodReturnType });
        nativeRegistry->registerNativeFunction("__reflect_getMethodParamTypes", { context, __reflect_getMethodParamTypes });
        nativeRegistry->registerNativeFunction("__reflect_getMethodParamCount", { context, __reflect_getMethodParamCount });
        nativeRegistry->registerNativeFunction("__reflect_getMethodModifiers", { context, __reflect_getMethodModifiers });
        nativeRegistry->registerNativeFunction("__reflect_isMethodAsync", { context, __reflect_isMethodAsync });
        nativeRegistry->registerNativeFunction("__reflect_isMethodGeneric", { context, __reflect_isMethodGeneric });

        // Constructor reflection
        nativeRegistry->registerNativeFunction("__reflect_getConstructorParamTypes", { context, __reflect_getConstructorParamTypes });
        nativeRegistry->registerNativeFunction("__reflect_getConstructorParamCount", { context, __reflect_getConstructorParamCount });
        nativeRegistry->registerNativeFunction("__reflect_getConstructorModifiers", { context, __reflect_getConstructorModifiers });

        // Annotation reflection
        nativeRegistry->registerNativeFunction("__reflect_hasClassAnnotation", { context, __reflect_hasClassAnnotation });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationParam", { context, __reflect_getAnnotationParam });
        nativeRegistry->registerNativeFunction("__reflect_hasAnnotationParam", { context, __reflect_hasAnnotationParam });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationParams", { context, __reflect_getAnnotationParams });

        // MYT-108 typed annotation parameter accessors
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationInt",     { context, __reflect_getAnnotationInt });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationFloat",   { context, __reflect_getAnnotationFloat });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationBool",    { context, __reflect_getAnnotationBool });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationString",  { context, __reflect_getAnnotationString });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationClass",   { context, __reflect_getAnnotationClass });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationClassNames", { context, __reflect_getAnnotationClassNames });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationIntArray", { context, __reflect_getAnnotationIntArray });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationFloatArray", { context, __reflect_getAnnotationFloatArray });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationBoolArray", { context, __reflect_getAnnotationBoolArray });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationStringArray", { context, __reflect_getAnnotationStringArray });
        nativeRegistry->registerNativeFunction("__reflect_isAnnotationParamNull", { context, __reflect_isAnnotationParamNull });
        nativeRegistry->registerNativeFunction("__reflect_hasMethodAnnotation",  { context, __reflect_hasMethodAnnotation });
        nativeRegistry->registerNativeFunction("__reflect_hasFieldAnnotation",   { context, __reflect_hasFieldAnnotation });
        // MYT-109: constructor-annotation reflection + meta-annotation query
        nativeRegistry->registerNativeFunction("__reflect_hasConstructorAnnotation",  { context, __reflect_hasConstructorAnnotation });
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationMeta",         { context, __reflect_getAnnotationMeta });
        // MYT-554: Annotation.getName() and Annotation.toObject().
        nativeRegistry->registerNativeFunction("__reflect_getAnnotationName",    { context, __reflect_getAnnotationName });
        nativeRegistry->registerNativeFunction("__reflect_annotationToObject",   { context, __reflect_annotationToObject });

        // Parameter reflection
        nativeRegistry->registerNativeFunction("__reflect_getMethodParameters", { context, __reflect_getMethodParameters });
        nativeRegistry->registerNativeFunction("__reflect_getConstructorParameters", { context, __reflect_getConstructorParameters });

        // MYT-110: parameter-level annotation reflection
        nativeRegistry->registerNativeFunction("__reflect_hasMethodParameterAnnotation",  { context, __reflect_hasMethodParameterAnnotation });
        nativeRegistry->registerNativeFunction("__reflect_hasConstructorParameterAnnotation",  { context, __reflect_hasConstructorParameterAnnotation });

        // MYT-544: kind predicates and type relations.
        registerTypeKindNatives(*nativeRegistry, context);
        // MYT-546: member types as Class handles, nullability.
        registerMemberTypeNatives(*nativeRegistry, context);
        // MYT-557: reflective arrays (lib/reflect/Array.mt).
        registerArrayNatives(*nativeRegistry, context);
        // MYT-556: discovery (lib/reflect's Library).
        registerDiscoveryNatives(*nativeRegistry, context);

        // MYT-543: canonical-mirror natives. MYT-555: the int natives above are
        // the plumbing lib/reflect calls with a mirror's own handle; the old
        // public int-handle lookups and invokes were removed (only their
        // functions remain, as the bases of these mirror natives).
        registerMirrorNatives(*nativeRegistry, context);
    }

    // ========== Helper Methods ==========

    void ReflectionNatives::validateArgCount(std::span<const Value> args, size_t expected, const std::string& funcName)
    {
        if (args.size() != expected)
        {
            throw errors::RuntimeException(funcName + " requires " + std::to_string(expected) +
                                          " argument" + (expected != 1 ? "s" : "") +
                                          ", got " + std::to_string(args.size()));
        }
    }

    int64_t ReflectionNatives::extractInt(const Value& arg, const std::string& funcName, const std::string& paramName)
    {
        if (!isInt(arg))
        {
            throw errors::RuntimeException(funcName + " requires " + paramName + " to be an int");
        }
        return asInt(arg);
    }

    std::string ReflectionNatives::extractString(const Value& arg, const std::string& funcName, const std::string& paramName)
    {
        // MYT-317: SSO-aware. Returns by value so STRING_INLINE inline bytes
        // materialize into a fresh std::string.
        if (isAnyString(arg))
        {
            return std::string(asStringView(arg));
        }
        throw errors::RuntimeException(funcName + " requires " + paramName + " to be a string");
    }

    bool ReflectionNatives::extractBool(const Value& arg, const std::string& funcName, const std::string& paramName)
    {
        if (!isBool(arg))
        {
            throw errors::RuntimeException(funcName + " requires " + paramName + " to be a bool");
        }
        return asBool(arg);
    }

    std::shared_ptr<ObjectInstance> ReflectionNatives::extractObject(
        const Value& arg, const std::string& funcName, const std::string& paramName)
    {
        if (!isObject(arg))
        {
            throw errors::RuntimeException(funcName + " requires " + paramName + " to be an object");
        }
        return asObject(arg);
    }

    Value ReflectionNatives::toHandleArray(const std::vector<int64_t>& handles)
    {
        auto result = std::make_shared<NativeArray>(handles.size(), ValueType::INT);
        for (size_t i = 0; i < handles.size(); ++i)
        {
            result->set(static_cast<int>(i), handles[i]);
        }
        return result;
    }

    std::string ReflectionNatives::valueTypeToTypeName(ValueType type)
    {
        switch (type)
        {
            case ValueType::INT: return "int";
            case ValueType::FLOAT: return "float";
            case ValueType::BOOL: return "bool";
            case ValueType::STRING: return "String";
            case ValueType::VOID: return "void";
            case ValueType::OBJECT: return "Object";
            case ValueType::ARRAY: return "Array";
            case ValueType::LAMBDA: return "Lambda";
            case ValueType::NULL_TYPE: return "null";
            default: return "unknown";
        }
    }


    void ReflectionNatives::cleanup()
    {
        // MYT-540: reflection state lives in each Environment's
        // ReflectionContext and dies with it; nothing process-wide is left to
        // clear. Kept for its callers (process exit, the test harness).
    }

    void ReflectionNatives::cleanup(const environment::Environment& owner)
    {
        if (auto* context = ReflectionContext::find(owner))
        {
            context->reset();
        }
    }

} // namespace reflection

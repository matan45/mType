#include "ReflectionNatives.hpp"
#include <cstddef>
#include <vector>
#include "core/MirrorRecords.hpp"
#include "core/ReflectionErrors.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstance.hpp"
#include "../value/ValueShim.hpp"
#include "../vm/runtime/VirtualMachine.hpp"

namespace reflection
{
    using namespace value;
    using Kind = ReflectionErrors::Kind;

    namespace
    {
        // Without caller context protected access cannot be verified, so both
        // private and protected require setAccessible(true).
        void requireFieldAccess(environment::NativeContext& ctx, const FieldMirror& field, bool accessible)
        {
            if (accessible) return;
            const auto access = field.field->getAccessModifier();
            if (access == ast::AccessModifier::PRIVATE)
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalAccess,
                                        "Cannot access private field. Call setAccessible(true) first.");
            }
            if (access == ast::AccessModifier::PROTECTED)
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalAccess,
                                        "Cannot access protected field. Call setAccessible(true) first.");
            }
        }
    }

    std::vector<Value> ReflectionNatives::argumentList(NativeContext& ctx, const Value& args, const std::string& funcName)
    {
        std::vector<Value> list;
        if (isNativeArray(args))
        {
            auto array = asNativeArray(args);
            list.reserve(array->size());
            for (size_t i = 0; i < array->size(); ++i)
            {
                list.push_back(array->get(i));
            }
        }
        else if (!isVoid(args) && !isNullType(args))
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    "Expected array for arguments parameter in " + funcName);
        }
        return list;
    }

    Value ReflectionNatives::readFieldChecked(NativeContext& ctx, const FieldMirror& field,
                                              const runtimeTypes::klass::ObjectInstance& instance, bool accessible)
    {
        requireFieldAccess(ctx, field, accessible);
        return instance.getFieldValue(field.fieldName);
    }

    void ReflectionNatives::writeFieldChecked(NativeContext& ctx, const FieldMirror& field,
                                              runtimeTypes::klass::ObjectInstance& instance, const Value& newValue,
                                              bool accessible)
    {
        requireFieldAccess(ctx, field, accessible);
        // accessible also bypasses the final check.
        if (field.field->isFinal() && field.field->isInitialized() && !accessible)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalAccess,
                                    "Cannot modify final field. Call setAccessible(true) first.");
        }
        instance.setField(field.fieldName, newValue);
    }

    Value ReflectionNatives::invokeChecked(NativeContext& ctx, const MethodMirror& method,
                                           const std::shared_ptr<runtimeTypes::klass::ObjectInstance>& instance,
                                           const Value& args, bool accessible, const std::string& funcName)
    {
        if (!ctx.vm)
        {
            throw errors::RuntimeException("VM not initialized for reflection method invocation");
        }
        if (!accessible && method.method->getAccessModifier() != ast::AccessModifier::PUBLIC)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalAccess, "Cannot invoke non-public method '" +
                                    method.methodName + "' without setting accessible to true");
        }
        std::vector<Value> argumentValues = argumentList(ctx, args, funcName);
        // Not wrapped: the target's own exception reaches the caller (MYT-552).
        return ctx.vm->invokeMethod(instance, method.methodName, argumentValues);
    }

    Value ReflectionNatives::constructChecked(NativeContext& ctx, const ConstructorMirror& ctor,
                                              const runtimeTypes::klass::ClassDefinition& classDef,
                                              const Value& args, bool accessible, const std::string& funcName)
    {
        if (!ctx.vm)
        {
            throw errors::RuntimeException("VM not initialized for reflection constructor invocation");
        }
        if (!accessible && ctor.constructor->getAccessModifier() != ast::AccessModifier::PUBLIC)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalAccess,
                                    "Cannot invoke non-public constructor without setting accessible to true");
        }
        // MYT-541: createObject has no abstract check of its own.
        if (classDef.isAbstract())
        {
            ReflectionErrors::raise(ctx.env, Kind::Instantiation,
                                    "Cannot instantiate abstract class: " + classDef.getName());
        }
        std::vector<Value> argumentValues = argumentList(ctx, args, funcName);
        return ctx.vm->createObject(classDef.getName(), argumentValues);
    }
}

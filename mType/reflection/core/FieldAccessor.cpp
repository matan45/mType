#include "FieldAccessor.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include "ClassMirrors.hpp"
#include "InvocationBinder.hpp"
#include "InvocationPlan.hpp"
#include "MirrorRecords.hpp"
#include "ReflectedValues.hpp"
#include "ReflectionContext.hpp"
#include "ReflectionErrors.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../value/NativeStoreCall.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/utils/UnloadedClass.hpp"

namespace reflection
{
    using namespace value;
    using Kind = ReflectionErrors::Kind;
    using runtimeTypes::klass::ClassDefinition;

    namespace
    {
        bool isNullish(const Value& v)
        {
            return isNullType(v) || isVoid(v);
        }

        // The value in the declaring class's own slot (a shadowed Base.tag
        // reads Base's slot); by name when the class has no slot for it.
        Value readSlot(const Value& self, const ClassDefinition& declaring, const std::string& name)
        {
            if (isValueObject(self))
            {
                return asValueObject(self)->getFieldValue(name);  // value classes do not extend
            }
            auto* instance = asObjectInstanceRaw(self);
            const size_t index = declaring.getOwnFieldIndex(name);
            if (index != SIZE_MAX && instance->hasFieldVector())
            {
                return instance->getFieldByIndex(index);
            }
            return instance->getFieldValue(name);
        }

        void writeSlot(const Value& self, const ClassDefinition& declaring, const std::string& name,
                       const Value& stored)
        {
            auto* instance = asObjectInstanceRaw(self);
            const size_t index = declaring.getOwnFieldIndex(name);
            if (index != SIZE_MAX && instance->hasFieldVector())
            {
                instance->setFieldByIndex(index, stored);
                return;
            }
            instance->setField(name, stored);  // the field exists: receiverOf checked the class
        }
    }

    const InvocationPlan& FieldAccessor::planOf(environment::NativeContext& ctx, ReflectionContext& context,
                                                const FieldMirror& field)
    {
        if (!field.invocation)
        {
            field.invocation = InvocationPlan::forField(context, field, ctx.env);
        }
        return *field.invocation;
    }

    void FieldAccessor::requireAccess(environment::NativeContext& ctx, const FieldMirror& field, bool accessible)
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

    void FieldAccessor::requireWritable(environment::NativeContext& ctx, const InvocationPlan& plan,
                                        const FieldMirror& field, bool accessible)
    {
        if (!field.field->isFinal()) return;
        if (field.field->isStatic())
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalAccess,
                                    "Cannot modify static final field " + plan.displayName);
        }
        if (!accessible)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalAccess,
                                    "Cannot modify final field " + plan.displayName +
                                    ". Call setAccessible(true) first.");
        }
    }

    Value FieldAccessor::receiverOf(environment::NativeContext& ctx, ReflectionContext& context,
                                    const FieldMirror& field, const InvocationPlan& plan, const Value& receiver,
                                    const char* verb)
    {
        if (isNullish(receiver))
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    std::string("Cannot ") + verb + " instance field " + plan.displayName +
                                    " on null");
        }
        Value self = receiver;
        if (auto box = ReflectedValues::boxed(receiver, ctx.env))
        {
            self = *box;  // as a compiled access on a raw int boxes it
        }
        const ClassDefinition* cls = ReflectedValues::classOf(self);
        const auto declaring = context.getClass(field.declaringClass);
        if (!cls || !declaring || !ReflectedValues::isSameOrSubclass(*cls, *declaring))
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    "Receiver of type " + ReflectedValues::typeNameOf(self) +
                                    " is not an instance of " + plan.declaringName + " (" + plan.displayName + ")" +
                                    vm::runtime::utils::UnloadedClass::because(cls));
        }
        // The fields of a HashMap / HashSet hold nothing while a native store
        // has its entries.
        if (!isValueObject(self))
        {
            NativeStoreCall::release(*asObjectInstanceRaw(self), ctx.env.get());
        }
        return self;
    }

    Value FieldAccessor::converted(environment::NativeContext& ctx, const InvocationPlan& plan, const Value& newValue)
    {
        return converted(ctx, plan.parameters.front(), "field ", plan.displayName, newValue);
    }

    Value FieldAccessor::converted(environment::NativeContext& ctx, const ParameterCheck& check,
                                   const char* kind, const std::string& name, const Value& newValue)
    {
        if (isNullish(newValue))
        {
            if (check.nullable) return newValue;
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    "Cannot set " + (kind + name) + " of type " + check.typeName + " to null");
        }
        std::optional<Value> stored = InvocationBinder::convert(ctx, check, newValue);
        if (!stored)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    "Cannot set " + (kind + name) + " of type " + check.typeName + " to " +
                                    ReflectedValues::typeNameOf(newValue));
        }
        return std::move(*stored);
    }

    Value FieldAccessor::convertForClass(const std::shared_ptr<environment::Environment>& env,
                                         ReflectionContext& context, int64_t classHandle, const std::string& name,
                                         const Value& newValue)
    {
        const Value value = isVoid(newValue) ? Value(nullptr) : newValue;
        const FieldMirror* field = context.fieldForStore(env, classHandle, name);
        if (!field)
        {
            return value;
        }
        environment::NativeContext ctx{env, nullptr};
        return converted(ctx, planOf(ctx, context, *field), value);
    }

    Value FieldAccessor::convertForStore(const std::shared_ptr<environment::Environment>& env, const Value& self,
                                         const std::string& name, const Value& newValue)
    {
        auto& context = ReflectionContext::install(*env);
        return convertForClass(env, context, ClassMirrors::handleOfValue(context, env, self), name, newValue);
    }

    Value FieldAccessor::convertForStaticStore(const std::shared_ptr<environment::Environment>& env,
                                               const std::shared_ptr<ClassDefinition>& cls, const std::string& name,
                                               const Value& newValue)
    {
        auto& context = ReflectionContext::install(*env);
        return convertForClass(env, context, context.getOrCreateClassHandle(cls), name, newValue);
    }

    Value FieldAccessor::convertForVariable(const std::shared_ptr<environment::Environment>& env,
                                            const std::string& name, const std::string& declaredType,
                                            const Value& newValue)
    {
        const Value value = isVoid(newValue) ? Value(nullptr) : newValue;
        if (declaredType.empty())
        {
            return value;
        }
        environment::NativeContext ctx{env, nullptr};
        return converted(ctx, InvocationPlan::forDeclaredType(declaredType, env), "variable ", name, value);
    }

    Value FieldAccessor::read(environment::NativeContext& ctx, ReflectionContext& context, const FieldMirror& field,
                              const Value& receiver, bool accessible)
    {
        requireAccess(ctx, field, accessible);
        if (field.field->isStatic())
        {
            return field.field->getValue();
        }
        const InvocationPlan& plan = planOf(ctx, context, field);
        const Value self = receiverOf(ctx, context, field, plan, receiver, "read");
        return readSlot(self, *context.getClass(field.declaringClass), field.fieldName);
    }

    void FieldAccessor::write(environment::NativeContext& ctx, ReflectionContext& context, const FieldMirror& field,
                              const Value& receiver, const Value& newValue, bool accessible)
    {
        requireAccess(ctx, field, accessible);
        const InvocationPlan& plan = planOf(ctx, context, field);
        requireWritable(ctx, plan, field, accessible);
        if (field.field->isStatic())
        {
            field.field->setValue(converted(ctx, plan, newValue));  // as SET_STATIC stores it
            return;
        }
        const Value self = receiverOf(ctx, context, field, plan, receiver, "write");
        if (isValueObject(self))
        {
            ReflectionErrors::raise(ctx.env, Kind::UnsupportedOperation,
                                    "Cannot set field " + plan.displayName + " on a value object");
        }
        writeSlot(self, *context.getClass(field.declaringClass), field.fieldName, converted(ctx, plan, newValue));
    }
}

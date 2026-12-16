#include "InvocationBinder.hpp"
#include <cstddef>
#include <optional>
#include "InvocationPlan.hpp"
#include "MirrorRecords.hpp"
#include "ReflectionContext.hpp"
#include "ReflectionErrors.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/NativeContext.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../value/NativeArray.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/VirtualMachine.hpp"
#include "../../vm/runtime/executors/TypeExecutor.hpp"
#include "../../vm/runtime/utils/BoxingUtils.hpp"
#include "../../vm/runtime/utils/RuntimeSubtypeChecker.hpp"

namespace reflection
{
    using namespace value;
    using Kind = ReflectionErrors::Kind;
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

        // A raw primitive as its box (a ValueObject, as compiled boxing makes
        // it); nullopt when it is not one or its box class is not loaded.
        std::optional<Value> boxed(const Value& v, const std::shared_ptr<environment::Environment>& env)
        {
            const char* boxClass = boxClassOf(CallBoundary::rawTag(v));
            if (!boxClass || !env || !env->findClass(boxClass)) return std::nullopt;
            return vm::runtime::utils::autoBoxPrimitive(v, env);
        }

        const ClassDefinition* classOf(const Value& v)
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

        // What a message calls the runtime type of `v`.
        std::string typeNameOf(const Value& v)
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
            return "value";
        }

        bool isSameOrSubclass(const ClassDefinition& cls, const ClassDefinition& ancestor)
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

        // Whether `cls` may receive a call of a method `method` declares.
        bool acceptsReceiver(ReflectionContext& context, const MethodMirror& method, const ClassDefinition& cls,
                             const std::shared_ptr<environment::Environment>& env)
        {
            if (auto declaring = context.getClass(method.declaringClass))
            {
                // Object's methods take any object, value objects included.
                return declaring->getName() == "Object" || isSameOrSubclass(cls, *declaring);
            }
            if (auto iface = context.getInterface(method.declaringClass))
            {
                return vm::runtime::utils::RuntimeSubtypeChecker::isSubtype(cls.getName(), iface->getName(), env.get());
            }
            return false;
        }

        [[noreturn]] void raiseArgument(environment::NativeContext& ctx, const InvocationPlan& plan, size_t index,
                                        const Value& arg)
        {
            const ParameterCheck& parameter = plan.parameters[index];
            const std::string where = "Argument " + std::to_string(index + 1) + " of " + plan.displayName;
            if (isNullType(arg) || isVoid(arg))
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                        where + ": null for a parameter of type " + parameter.typeName +
                                        " that is not nullable");
            }
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    where + ": expected " + parameter.typeName + ", got " + typeNameOf(arg));
        }

        // A class, interface or array parameter: an instance of it; a lambda
        // for a functional interface; a raw primitive whose box is one (boxed,
        // or raw for a type parameter).
        std::optional<Value> bindReference(environment::NativeContext& ctx, const ParameterCheck& parameter,
                                           const Value& arg)
        {
            if (isLambda(arg))
            {
                return parameter.functional ? std::optional<Value>(arg) : std::nullopt;
            }
            if (CallBoundary::rawTag(arg) != PrimitiveTypeTag::NONE)
            {
                auto box = boxed(arg, ctx.env);
                if (!box || !vm::runtime::TypeExecutor::checkInstanceOfByName(*box, parameter.typeName, ctx.env))
                {
                    return std::nullopt;
                }
                return parameter.generic ? arg : *box;
            }
            // The common case first: an object of exactly the parameter's class.
            if (const ClassDefinition* own = classOf(arg); own && own->getName() == parameter.typeName) return arg;
            if (vm::runtime::TypeExecutor::checkInstanceOfByName(arg, parameter.typeName, ctx.env)) return arg;
            return std::nullopt;
        }
    }

    std::vector<Value> InvocationBinder::argumentValues(environment::NativeContext& ctx, const Value& args,
                                                        const std::string& funcName)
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

    Value InvocationBinder::bindArgument(environment::NativeContext& ctx, const InvocationPlan& plan, size_t index,
                                         const Value& arg)
    {
        const ParameterCheck& parameter = plan.parameters[index];
        if (isNullType(arg) || isVoid(arg))
        {
            if (parameter.nullable) return arg;
            raiseArgument(ctx, plan, index, arg);
        }
        std::optional<Value> bound;
        switch (parameter.slot.kind)
        {
        case CallBoundary::Kind::Primitive:
            bound = CallBoundary::toPrimitive(arg, parameter.slot.tag);
            break;
        case CallBoundary::Kind::Box:
            bound = parameter.generic && CallBoundary::rawTag(arg) == parameter.slot.tag
                ? std::optional<Value>(arg)
                : CallBoundary::toBox(arg, parameter.slot.tag, ctx.env);
            break;
        case CallBoundary::Kind::Any:
            bound = arg;
            break;
        case CallBoundary::Kind::Lambda:
            if (isLambda(arg)) bound = arg;
            break;
        case CallBoundary::Kind::Reference:
            bound = bindReference(ctx, parameter, arg);
            break;
        }
        if (!bound) raiseArgument(ctx, plan, index, arg);
        return *bound;
    }

    void InvocationBinder::bindArguments(environment::NativeContext& ctx, const InvocationPlan& plan,
                                         std::vector<Value>& args)
    {
        if (args.size() != plan.parameters.size())
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    plan.displayName + " takes " + std::to_string(plan.parameters.size()) +
                                    " argument(s), got " + std::to_string(args.size()));
        }
        for (size_t i = 0; i < args.size(); ++i)
        {
            args[i] = bindArgument(ctx, plan, i, args[i]);
        }
    }

    const InvocationPlan& InvocationBinder::methodPlan(environment::NativeContext& ctx, ReflectionContext& context,
                                                       const MethodMirror& method, int64_t methodId)
    {
        if (!method.invocation)
        {
            method.invocation = InvocationPlan::forMethod(context, method, methodId, ctx.env);
        }
        return *method.invocation;
    }

    const InvocationPlan& InvocationBinder::constructorPlan(environment::NativeContext& ctx, ReflectionContext& context,
                                                            const ConstructorMirror& ctor)
    {
        if (!ctor.invocation)
        {
            ctor.invocation = InvocationPlan::forConstructor(context, ctor,
                                                             context.typeSubstitutionOf(ctor.instantiatedClass), ctx.env);
        }
        return *ctor.invocation;
    }

    Value InvocationBinder::bindReceiver(environment::NativeContext& ctx, ReflectionContext& context,
                                         const MethodMirror& method, const Value& receiver,
                                         const ClassDefinition*& receiverClass)
    {
        receiverClass = nullptr;
        if (method.method->isStatic())
        {
            return std::monostate{};  // Java: a static method ignores the receiver
        }
        const InvocationPlan& plan = *method.invocation;
        if (isNullType(receiver) || isVoid(receiver))
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    "Cannot invoke instance method " + plan.displayName + " on null");
        }
        Value self = receiver;
        if (auto box = boxed(receiver, ctx.env))
        {
            self = *box;  // as a compiled call on a raw int boxes its receiver
        }
        receiverClass = classOf(self);
        if (!receiverClass || !acceptsReceiver(context, method, *receiverClass, ctx.env))
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    "Receiver of type " + typeNameOf(self) + " is not an instance of " +
                                    plan.declaringName + " (" + plan.displayName + ")");
        }
        return self;
    }

    const vm::runtime::utils::ResolvedCallTarget& InvocationBinder::targetFor(environment::NativeContext& ctx,
                                                                              ReflectionContext& context,
                                                                              const MethodMirror& method,
                                                                              const ClassDefinition* receiverClass)
    {
        InvocationPlan& plan = *method.invocation;
        const auto& definition = *method.method;
        // Private and final methods are not overridden: no dispatch.
        const bool dispatches = receiverClass && !definition.isStatic() && !definition.isFinal() &&
                                definition.getAccessModifier() != ast::AccessModifier::PRIVATE;
        const ClassDefinition* key = dispatches ? receiverClass : nullptr;
        if (plan.hasTarget && plan.cachedReceiver == key && ctx.vm->isCurrent(plan.cachedTarget))
        {
            return plan.cachedTarget;
        }
        plan.forgetTarget();
        plan.cachedTarget = dispatches ? ctx.vm->resolveOverrideTarget(*receiverClass, definition, plan.declaringName)
                                       : ctx.vm->resolveDeclaredTarget(definition, plan.declaringName);
        plan.cachedReceiver = key;
        plan.hasTarget = true;
        return plan.cachedTarget;
    }

    BoundInvocation InvocationBinder::bindMethod(environment::NativeContext& ctx, ReflectionContext& context,
                                                 const MethodMirror& method, int64_t methodId, const Value& receiver,
                                                 const Value& args, bool accessible, const std::string& funcName)
    {
        if (!ctx.vm)
        {
            throw errors::RuntimeException("VM not initialized for reflection method invocation");
        }
        if (!accessible && method.method->getAccessModifier() != ast::AccessModifier::PUBLIC)
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalAccess,
                                    std::string(method.method->isStatic() ? "Cannot invoke non-public static method '"
                                                                          : "Cannot invoke non-public method '") +
                                    method.methodName + "' without setting accessible to true");
        }
        const InvocationPlan& plan = methodPlan(ctx, context, method, methodId);
        const ClassDefinition* receiverClass = nullptr;
        BoundInvocation bound;
        bound.receiver = bindReceiver(ctx, context, method, receiver, receiverClass);
        bound.arguments = argumentValues(ctx, args, funcName);
        bindArguments(ctx, plan, bound.arguments);
        bound.target = targetFor(ctx, context, method, receiverClass);
        return bound;
    }
}

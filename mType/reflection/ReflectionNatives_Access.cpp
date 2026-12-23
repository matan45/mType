#include "ReflectionNatives.hpp"
#include <cstddef>
#include <vector>
#include "core/InvocationBinder.hpp"
#include "core/InvocationPlan.hpp"
#include "core/InvocationTargetWrapper.hpp"
#include "core/MirrorRecords.hpp"
#include "core/ReflectionContext.hpp"
#include "core/ReflectionErrors.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../errors/RuntimeException.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstance.hpp"
#include "../value/ValueObject.hpp"
#include "../value/ValueShim.hpp"
#include "../vm/runtime/VirtualMachine.hpp"
#include "../vm/runtime/utils/ClasslessObjectMethods.hpp"

namespace reflection
{
    using namespace value;
    using Kind = ReflectionErrors::Kind;
    using vm::runtime::utils::ClasslessObjectMethods;

    std::vector<int64_t> ReflectionNatives::classHandles(NativeContext& ctx, ReflectionContext& context,
                                                         const Value& types, const std::string& funcName)
    {
        if (!isNativeArray(types))
        {
            ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                    funcName + " requires the parameter types as an array of Class");
        }
        auto array = asNativeArray(types);
        std::vector<int64_t> handles;
        handles.reserve(array->size());
        for (size_t i = 0; i < array->size(); ++i)
        {
            const Value element = array->get(i);
            if (isInt(element))
            {
                handles.push_back(asInt(element));
                continue;
            }
            if (isNullType(element) || isVoid(element))
            {
                ReflectionErrors::raise(ctx.env, Kind::IllegalArgument,
                                        "Parameter type " + std::to_string(i + 1) + " is null in " + funcName);
            }
            handles.push_back(context.resolveMirror(ctx.env, element, HandleType::CLASS).handle);
        }
        return handles;
    }

    namespace
    {
        // MYT-724: an Object method on an array, a promise or a lambda, as a
        // compiled call answers it (a lambda asks for the qualified name).
        Value invokeClassless(environment::NativeContext& ctx, const MethodMirror& method,
                              const BoundInvocation& bound)
        {
            Value result;
            if (!ClasslessObjectMethods::tryInvoke(bound.receiver, "Object::" + method.methodName, bound.arguments,
                                                  ctx.env, result))
            {
                throw errors::RuntimeException(
                    ClasslessObjectMethods::notFoundMessage(bound.receiver, method.methodName));
            }
            return result;
        }
    }

    Value ReflectionNatives::invokeChecked(NativeContext& ctx, ReflectionContext& context, const MethodMirror& method,
                                           int64_t methodId, const Value& receiver, const Value& args,
                                           bool accessible, const std::string& funcName)
    {
        // MYT-550: exactly this method, every check before the call.
        BoundInvocation bound = InvocationBinder::bindMethod(ctx, context, method, methodId, receiver, args,
                                                             accessible, funcName);
        // MYT-552: what the target throws arrives as an InvocationTargetException.
        return InvocationTargetWrapper::call(ctx.env, [&] {
            return bound.target ? ctx.vm->invokeResolved(*bound.target, bound.receiver, bound.arguments)
                                : invokeClassless(ctx, method, bound);
        });
    }

    namespace
    {
        // As `new` of a value class makes a value object (MYT-551).
        Value asConstructed(Value made, const runtimeTypes::klass::ClassDefinition& classDef)
        {
            if (classDef.isValueClass() && isObject(made))
            {
                return Value(asObject(made)->toValueObject());
            }
            return made;
        }
    }

    Value ReflectionNatives::constructChecked(NativeContext& ctx, ReflectionContext& context,
                                              const ConstructorMirror& ctor, const Value& args, bool accessible,
                                              const std::string& funcName)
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
        // MYT-551: the class the mirror instantiates (Box<Int> for a closed
        // view) and its type bindings, read once into the plan.
        const InvocationPlan& plan = InvocationBinder::constructorPlan(ctx, context, ctor);
        const auto& classDef = plan.instantiated;
        if (!classDef)
        {
            throw errors::RuntimeException("Invalid class handle");
        }
        // MYT-541: createObject has no abstract check of its own.
        if (classDef->isAbstract())
        {
            ReflectionErrors::raise(ctx.env, Kind::Instantiation,
                                    "Cannot instantiate abstract class: " + classDef->getName());
        }
        // MYT-550 / MYT-551: the arguments checked and converted against this
        // constructor's parameters, then exactly it runs.
        std::vector<Value> values = InvocationBinder::argumentValues(ctx, args, funcName);
        InvocationBinder::bindArguments(ctx, plan, values);
        Value made = InvocationTargetWrapper::call(ctx.env, [&] {  // MYT-552
            return ctx.vm->constructWith(classDef, plan.typeBindings, ctor.constructor.get(), values);
        });
        return asConstructed(std::move(made), *classDef);
    }

    Value ReflectionNatives::constructDefault(NativeContext& ctx, ReflectionContext& context, int64_t classHandle)
    {
        auto classDef = context.getClass(classHandle);
        if (!ctx.vm || !classDef)
        {
            throw errors::RuntimeException("VM not initialized for reflection constructor invocation");
        }
        if (classDef->isAbstract())
        {
            ReflectionErrors::raise(ctx.env, Kind::Instantiation,
                                    "Cannot instantiate abstract class: " + classDef->getName());
        }
        const auto bindings = context.typeBindingsOf(classHandle);
        Value made = InvocationTargetWrapper::call(ctx.env, [&] {  // MYT-552
            return ctx.vm->constructWith(classDef, bindings, nullptr, {});
        });
        return asConstructed(std::move(made), *classDef);
    }
}

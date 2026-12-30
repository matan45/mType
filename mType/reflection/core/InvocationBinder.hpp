#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include "../../value/ValueType.hpp"
#include "../../vm/runtime/utils/ResolvedCallTarget.hpp"

namespace environment
{
    struct NativeContext;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace reflection
{
    class ReflectionContext;
    class InvocationPlan;
    struct ParameterCheck;
    struct MethodMirror;
    struct ConstructorMirror;

    /// MYT-550: a reflective call ready to run (VirtualMachine::invokeResolved).
    struct BoundInvocation
    {
        // MYT-659: the plan's cached target itself, not a copy (a copy took
        // two strings per call). A call the target makes may re-resolve that
        // cache (the same Method on a receiver of another class), so it must
        // be read only before the target runs: invokeResolved reads
        // everything it needs (the frame's program, function and name, and
        // isAsync) before it enters the callee, and nothing after.
        // MYT-724: null for an Object method on an array or a promise, which
        // ClasslessObjectMethods answers.
        const vm::runtime::utils::ResolvedCallTarget* target = nullptr;
        value::Value receiver;  // std::monostate for a static method
        std::vector<value::Value> arguments;
    };

    /**
     * @brief MYT-550: binds a reflective call to exactly the member its mirror
     * denotes, checking everything before any frame is pushed
     *
     * Method.invoke: access, then the receiver, then the argument count,
     * then each argument; the first that fails raises IllegalAccessException
     * or IllegalArgumentException, so the target never starts. Then the call
     * target: an instance method dispatches by its exact signature on the
     * receiver's class (an override runs, as in Java and C#; private and
     * final methods do not dispatch), a static method is itself.
     *
     * Receiver: ignored for a static method (Java); for an instance method
     * null is an IllegalArgumentException, a raw primitive is boxed (as a
     * compiled call on it is), an object or value object must be an instance
     * of the declaring class or interface.
     *
     * Arguments are converted as a compiled call converts them
     * (vm::runtime::utils::CallBoundary): `int` widens to `float`, `int` and
     * `Int` box and unbox, a lambda is accepted for the interface it was made
     * for (made for none, for any functional one), null only for a parameter
     * declared `?` (D4). A type parameter is checked by its erasure, and a raw
     * primitive passed to one stays raw.
     */
    class InvocationBinder
    {
    public:
        /// The values of a reflective call's argument array: its elements, or
        /// none for void / null; anything else is an IllegalArgumentException.
        static std::vector<value::Value> argumentValues(environment::NativeContext& ctx, const value::Value& args,
                                                        const std::string& funcName);

        static BoundInvocation bindMethod(environment::NativeContext& ctx, ReflectionContext& context,
                                          const MethodMirror& method, int64_t methodId, const value::Value& receiver,
                                          const value::Value& args, bool accessible, const std::string& funcName);

        /// Checks and converts `args` in place against `plan`'s parameters
        /// (count first, then each argument).
        static void bindArguments(environment::NativeContext& ctx, const InvocationPlan& plan,
                                  std::vector<value::Value>& args);

        /// MYT-553: a non-null `arg` converted to `parameter` as a compiled call
        /// converts it (the rules above); nullopt when it does not convert.
        /// Field.set (FieldAccessor) checks its value with it too.
        static std::optional<value::Value> convert(environment::NativeContext& ctx, const ParameterCheck& parameter,
                                                   const value::Value& arg);

        /// The plan of `ctor` instantiated as its declaring view (Box<Int>), built on first use.
        static const InvocationPlan& constructorPlan(environment::NativeContext& ctx, ReflectionContext& context,
                                                     const ConstructorMirror& ctor);

    private:
        static const InvocationPlan& methodPlan(environment::NativeContext& ctx, ReflectionContext& context,
                                                const MethodMirror& method);
        static value::Value bindReceiver(environment::NativeContext& ctx, ReflectionContext& context,
                                         const MethodMirror& method, const value::Value& receiver,
                                         const runtimeTypes::klass::ClassDefinition*& receiverClass);
        static value::Value bindArgument(environment::NativeContext& ctx, const InvocationPlan& plan, size_t index,
                                         const value::Value& arg);
        static const vm::runtime::utils::ResolvedCallTarget& targetFor(environment::NativeContext& ctx,
                                                                       ReflectionContext& context,
                                                                       const MethodMirror& method,
                                                                       const runtimeTypes::klass::ClassDefinition* receiverClass);
    };
}

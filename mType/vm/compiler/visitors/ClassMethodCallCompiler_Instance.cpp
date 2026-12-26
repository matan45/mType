#include "ClassCompiler.hpp"
#include "ElementRead.hpp"
#include "GenericScopeHelper.hpp"
#include "InstanceCallee.hpp"
#include "KeptArguments.hpp"
#include "ObjectEqualsArgument.hpp"
#include "TypedArgumentCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include "../validation/CompileTimeValidator.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../optimization/PrimitiveMethodOptimizer.hpp"
#include "../types/NullFactKey.hpp"
#include "../types/NullFlowPreview.hpp"
#include "../types/ReflectForwarderIntrinsic.hpp"
#include "../types/ObjectEqualsFallback.hpp"
#include "../types/ObjectMethodFallback.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        // MYT-724: Object's methods are the only members of the built-in
        // Promise. Refused here, so that the error names Promise, not Object.
        void requirePromiseMember(const CompilerContext& ctx, const std::string& receiverType,
                                  const ast::MethodCallNode& node)
        {
            if (!::types::BuiltinPromise::isNamedBy(receiverType, ctx.env.get()))
            {
                return;
            }
            auto objectClass = ctx.env->findClass("Object");
            if (objectClass && objectClass->getAllInstanceMethodOverloads(node.getMethodName()).empty())
            {
                throw errors::TypeException("Instance method '" + node.getMethodName() +
                                                "' not found in class 'Promise' or its parent classes",
                                            node.getLocation());
            }
        }

        // MYT-631: the receiver that compileInstanceCallWithWriteBack left for
        // this call, null when there is none.
        const CallReceiver* takeCallReceiver(CompilerContext& ctx, const ast::MethodCallNode& node)
        {
            const CallReceiver* left = std::exchange(ctx.callReceiver, nullptr);
            return left && left->call == &node ? left : nullptr;
        }

        void compileReceiver(CompilerContext& ctx, const ast::MethodCallNode& node, const CallReceiver* valueReceiver)
        {
            if (valueReceiver)
            {
                ctx.typeInference.endChain();
                valueReceiver->emit();
                return;
            }
            // MYT-602: the expected type of the whole expression is not the
            // receiver's (`Stream<String> s = Streams::of(ints).map(...)`);
            // hide it so return-context inference doesn't see it.
            ctx.pushExpectedTypeContext(types::ExpectedTypeContext::none());
            ctx.typeInference.goDownTo(node.getObject());
            node.getObject()->accept(ctx.visitor);
            ctx.popExpectedTypeContext();
        }

        // The arguments are on the stack and may have changed the receiver:
        // reads it now, and puts it below them.
        void readReceiverBelowArguments(CompilerContext& ctx, ast::MethodCallNode& node,
                                        const CallReceiver& valueReceiver)
        {
            const KeptArguments kept(ctx, node.getArgumentCount(), &node);
            // What `?.` tested for null.
            const size_t tested = node.getIsSafe() ? valueReceiver.depth : 0;
            for (size_t i = 0; i < tested; ++i)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::POP, &node);
            }
            valueReceiver.emit();
            kept.load();
        }

        // MYT-749: the arguments of `k?.m(k)` run when k is not null.
        std::optional<std::string> notNullInArguments(const ast::MethodCallNode& node)
        {
            return node.getIsSafe() ? types::NullFactKey::throughSafe(node.getObject()) : std::nullopt;
        }

        // The arguments are checked in the state that the receiver leaves.
        void previewReceiver(types::NullFlowPreview& flow, const ast::MethodCallNode& node,
                             const std::optional<std::string>& notNull)
        {
            flow.evaluate(node.getObject());
            if (notNull)
            {
                flow.narrow(*notNull);
            }
        }

        void narrowReceiver(CompilerContext& ctx, const std::optional<std::string>& notNull)
        {
            if (notNull)
            {
                ctx.typeInference.endChain();
                ctx.nullNarrowing.narrowToNonNull(*notNull);
            }
        }

        // MYT-374: `obj?.method()` is a DUP + JUMP_IF_NULL short-circuit: a
        // null receiver is popped and null pushed (emitSkippedCall), any other
        // makes the call. Returns the jump of the null, 0 for a plain `.`.
        size_t emitReceiverTest(CompilerContext& ctx, ast::MethodCallNode& node)
        {
            if (!node.getIsSafe())
            {
                return 0;
            }
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, &node);
            return ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_NULL, &node);
        }

        // Where a null receiver of `?.` goes: null is the result. `skipped` is
        // what is known about null there: no argument has run.
        void emitSkippedCall(CompilerContext& ctx, ast::MethodCallNode& node, size_t receiverIsNull,
                             const types::NullFlowState& skipped)
        {
            const size_t end = ctx.emitter.emitJump(bytecode::OpCode::JUMP, &node);
            ctx.emitter.patchJump(receiverIsNull);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, &node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, &node);
            ctx.emitter.patchJump(end);
            ctx.nullNarrowing.join(skipped);
        }
    }

    std::string ClassCompiler::instanceReceiverType(const ast::MethodCallNode& node) const
    {
        // MYT-723, MYT-724: Object, for its methods on an interface, array or promise.
        const std::string declared =
            ctx.typeInference.receiverByBound(ctx.typeInference.inferExpressionClassName(node.getObject()), node);
        requirePromiseMember(ctx, declared, node);
        const std::string receiverType = types::ObjectMethodFallback::receiverTypeOf(
            *ctx.env, declared, node.getMethodName(), node.getArgumentCount());
        return types::ObjectEqualsFallback::receiverTypeOf(*ctx.env, ctx.typeInference, receiverType,
                                                           node.getMethodName(), node.getArguments());
    }

    void ClassCompiler::compileInstanceMethodCall(ast::MethodCallNode* node)
    {
        const CallReceiver* valueReceiver = takeCallReceiver(ctx, *node);
        const bool lateReceiver = valueReceiver && valueReceiver->afterArguments;

        // Nothing is compiled until the callee is known: what is inferred about
        // the receiver and the arguments is kept, for nested calls.
        const types::TypeInferenceEngine::ChainScope chain(ctx.typeInference);
        std::optional<types::NullFlowPreview> flow(std::in_place, &ctx.nullNarrowing, ctx.typeInference);
        const auto notNull = notNullInArguments(*node);
        previewReceiver(*flow, *node, notNull);
        const std::string receiverType = instanceReceiverType(*node);
        const std::string callName =
            receiverType.empty() ? node->getMethodName() : resolveInstanceCallName(node, receiverType);
        const InstanceCallee callee(ctx, *node, receiverType, callName);
        if (!callee.inferredResult().empty())
        {
            ctx.resolvedTypes[node] = callee.inferredResult();
        }
        // Also when there are none: the bindings of a call this one is an
        // argument of are not this method's.
        ctx.pushGenericTypeBindings(callee.bindings());
        const std::string runName = receiverType.empty() ? primitiveCallName(node) : callName;
        validateInstanceCall(node, receiverType, callee);
        flow.reset();
        ElementRead::setTakesNull(node->getObject(), node->getIsSafe());

        // `?.` needs the receiver first in any case: null skips the arguments.
        if (!lateReceiver || node->getIsSafe())
        {
            compileReceiver(ctx, *node, valueReceiver);
        }

        const size_t receiverIsNull = emitReceiverTest(ctx, *node);
        // MYT-749: a null receiver skips the arguments and what they assign.
        const types::NullFlowState skipped = ctx.nullNarrowing.state();
        narrowReceiver(ctx, notNull);

        TypedArgumentCompiler::compile(ctx, node->getArguments(), callee.parameters(), !callee.isNative());
        ctx.popGenericTypeBindings();
        if (lateReceiver)
        {
            requireNonNullCallReceiver(*node);
            readReceiverBelowArguments(ctx, *node, *valueReceiver);
        }
        emitInstanceCall(node, callee, runName, lateReceiver);
        if (node->getIsSafe())
        {
            emitSkippedCall(ctx, *node, receiverIsNull, skipped);
        }
    }

    void ClassCompiler::validateInstanceCall(ast::MethodCallNode* node, const std::string& receiverType,
                                             const InstanceCallee& callee)
    {
        const std::string& methodName = node->getMethodName();
        const auto& arguments = node->getArguments();
        validateReceiverMethodExists(receiverType, methodName, arguments.size(), node->getLocation());

        ObjectEqualsArgument::require(ctx, receiverType, methodName, arguments, node->getLocation());
        if (!receiverType.empty())
        {
            if (callee.isClassMethod())
            {
                paramValidator->validateMethodParameters(methodName, callee.declaringName(), arguments,
                                                         node->getLocation());
            }
            // MYT-611: an interface receiver is checked against its signature.
            paramValidator->validateInterfaceMethodParameters(methodName, receiverType, arguments,
                                                              callee.ownTypeArguments(), node->getLocation());
        }

        // `obj?.method()` permits a nullable receiver.
        if (!node->getIsSafe())
        {
            requireNonNullCallReceiver(*node);
        }
    }

    void ClassCompiler::requireNonNullCallReceiver(const ast::MethodCallNode& node)
    {
        if (!isReceiverNonNullable(node.getObject()))
        {
            throw errors::TypeException(
                "Cannot call method '" + node.getMethodName() + "' on nullable receiver. "
                "Add a null check (if (x != null) { ... }) or change the receiver's declared type to non-nullable.",
                node.getLocation()
            );
        }
    }

    void ClassCompiler::emitInstanceCall(ast::MethodCallNode* node, const InstanceCallee& callee,
                                         const std::string& callName, bool receiverMayBeNull)
    {
        const std::string& methodName = node->getMethodName();
        const std::string& receiverClass = callee.receiverClass();
        const uint64_t argCount = node->getArgumentCount();
        // It pushes no frame that would take staged type arguments.
        if (PrimitiveMethodOptimizer::canOptimizeMethod(receiverClass, methodName, argCount))
        {
            ctx.emitter.emitWithLocation(PrimitiveMethodOptimizer::getOptimizedOpCode(receiverClass, methodName), node);
            return;
        }

        // MYT-228: the method's own type arguments go into the next frame. The
        // class's are read from the receiver.
        emitBindTypeArgsForMethodCall(node, callee.positionalTypeArguments());

        // MYT-659: lib/reflect's one-line wrappers (Method.invoke, ...)
        // compile to their native, the receiver as its first argument.
        const auto* forwarder = callee.hasInterfaceReceiver() ? nullptr
            : types::ReflectForwarderIntrinsic::match(*ctx.env, receiverClass, methodName, callName, argCount,
                                                      node->hasGenericTypeArguments());
        if (forwarder)
        {
            // [receiver, args...] is already the native's argument list. CALL
            // always pushes the native's result, as CALL_METHOD pushes a
            // method's (a void one's null), so a statement's POP stays balanced.
            const uint64_t nativeNameIndex = ctx.program.getConstantPool().addString(forwarder->native);
            ctx.emitter.emitWithLocation(bytecode::OpCode::CALL, nativeNameIndex, argCount + 1, node);
            return;
        }
        const uint64_t methodNameIndex = ctx.program.getConstantPool().addString(callName);
        ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD, methodNameIndex, argCount, node);
        if (!receiverMayBeNull)
        {
            ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
        }
    }
}
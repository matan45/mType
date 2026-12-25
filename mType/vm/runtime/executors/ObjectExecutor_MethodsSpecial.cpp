#include "ObjectExecutor.hpp"
#include "../VirtualMachine.hpp"
#include "../utils/ErrorLocationHelper.hpp"
#include "../utils/ClasslessObjectMethods.hpp"
#include "../utils/LambdaProgram.hpp"
#include "../context/SharedStackFramePool.hpp"
#include "../../../value/ObjectInstancePool.hpp"
#include "../../../value/NativeStoreCall.hpp"
#include "../../../value/SmallArgsBuffer.hpp"
#include "../../../value/NativeArray.hpp"
#include "../../../debugger/DebugHookHelper.hpp"
#include "../../profiler/ProfilerHookHelper.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../constants/StdlibContract.hpp"

namespace vm::runtime
{
    namespace stdlib = ::constants::stdlib;

    void ObjectExecutor::invokeLambdaMethod(std::shared_ptr<BytecodeLambda> lambda,
                                           std::span<const value::Value> args,
                                           const std::string& methodName) {
        size_t lambdaStart = lambda->instructionPointer;
        size_t paramCount = lambda->parameterCount;

        if (args.size() != paramCount) {
            utils::ErrorLocationHelper::throwRuntimeError(context,
                "Lambda expects " + std::to_string(paramCount) +
                " arguments but got " + std::to_string(args.size()));
        }

        // MYT-636: the lambda runs in the program that created it (a library's
        // lambda in the library's program), and its frame says so: the frames
        // of its callees take their program index from it.
        const bytecode::BytecodeProgram* callerProgram = context.program;
        static const std::vector<const bytecode::BytecodeProgram*> noLoadedPrograms;
        const auto target = utils::resolveLambdaProgram(
            *lambda, vm ? vm->getLoadedPrograms() : noLoadedPrograms, callerProgram,
            context.callStack.empty() ? 0 : context.callStack.back().programIndex, environment);

        CallFrame frame;
        frame.returnAddress = context.instructionPointer;
        frame.frameBase = context.stackManager->size();
        frame.localBase = context.stackManager->size();
        // Use the lambda's unique function name (e.g., __lambda_0) for metadata/exception table lookup.
        // MYT-197: 4-byte handle copy; fall back to an interned display name
        // only for lambdas created outside handleLambda.
        if (lambda->functionName != bytecode::INVALID_FN_HANDLE) {
            frame.functionName = lambda->functionName;
        } else {
            std::string fallback = lambda->creatingClassName.empty()
                ? "<lambda>"
                : lambda->creatingClassName + "::<lambda>";
            frame.functionName = target.program->internFrameName(fallback);
        }
        frame.thisInstance = lambda->capturedThis;
        frame.originatingLambda = lambda;
        frame.definingClassName = lambda->creatingClassName;
        frame.programIndex = target.index;
        const bytecode::FunctionNameHandle frameName = frame.functionName;

        context.pushCallFrame(std::move(frame));
        context.program = target.program;

        const std::string& frameNameStr = context.program->getFrameName(frameName);
        vm::profiler::ProfilerHookHelper::onFunctionEntry(frameNameStr);

        if (debugger::DebugHookHelper::isDebuggingEnabled()) {
            // The call site is in the caller's program.
            auto sourceLoc = callerProgram->getSourceLocation(context.instructionPointer);
            if (sourceLoc) {
                errors::SourceLocation errorsLoc(sourceLoc->filename, sourceLoc->line, sourceLoc->column);
                debugger::DebugHookHelper::enterFunctionHook(frameNameStr, errorsLoc);
            } else {
                auto lambdaStartLoc = context.program->getSourceLocation(lambdaStart);
                if (lambdaStartLoc) {
                    errors::SourceLocation errorsLoc(lambdaStartLoc->filename, lambdaStartLoc->line, lambdaStartLoc->column);
                    debugger::DebugHookHelper::enterFunctionHook(frameNameStr, errorsLoc);
                } else {
                    debugger::DebugHookHelper::enterFunctionHook(frameNameStr, errors::SourceLocation());
                }
            }
        }

        // Create a SharedStackFrame for this lambda invocation to support nested closures.
        // Link it to the parent frame so nested lambdas can access parent variables.
        auto newSharedFrame = makePooledFrame();
        newSharedFrame->parentFrame = lambda->capturedFrame;
        if (!context.callStack.empty()) {
            context.callStack.back().sharedFrame = newSharedFrame;
        }

        // MYT-197: O(1) handle lookup for parameter type information.
        auto* lambdaMetadata = context.program->getFunctionMeta(lambda->functionName);

        // Push arguments as locals (indices 0, 1, 2, ...).
        // Also register them by name in SharedStackFrame for nested lambda capture.
        for (size_t i = 0; i < args.size(); ++i) {
            value::Value argValue = args[i];

            // Auto-box primitive arguments if lambda expects boxed types
            if (lambdaMetadata && i < lambdaMetadata->parameterTypes.size()) {
                std::string expectedType = lambdaMetadata->parameterTypes[i];

                bool needsBoxing = false;
                std::string boxClassName;

                if (expectedType == "Int" && value::isInt(argValue)) {
                    needsBoxing = true;
                    boxClassName = "Int";
                }
                else if (expectedType == "Float" && (value::isFloat(argValue) || value::isInt(argValue))) {
                    needsBoxing = true;
                    boxClassName = "Float";
                }
                else if (expectedType == "Bool" && value::isBool(argValue)) {
                    needsBoxing = true;
                    boxClassName = "Bool";
                }
                else if (expectedType == "String" && value::isAnyString(argValue)) {
                    // MYT-317: STRING_INLINE also auto-boxes into String.
                    needsBoxing = true;
                    boxClassName = "String";
                }

                if (needsBoxing) {
                    auto classDef = environment->findClass(boxClassName);
                    if (classDef) {
                        if (classDef->isValueClass()) {
                            auto valueObj = std::make_shared<value::ValueObject>(classDef);
                            valueObj->setField(stdlib::box::VALUE, argValue);
                            argValue = value::Value(valueObj);
                        } else {
                            std::unordered_map<std::string, std::string> emptyBindings;
                            auto boxedInstance = value::ObjectInstancePool::getInstance().acquire(classDef, emptyBindings);
                            boxedInstance->setField(stdlib::box::VALUE, argValue);
                            argValue = boxedInstance;
                        }
                    }
                }
            }

            context.stackManager->push(argValue);

            if (i < lambda->parameterNames.size()) {
                std::string paramName = lambda->parameterNames[i];
                if (!paramName.empty()) {
                    newSharedFrame->setLocal(paramName, i, argValue);
                }
            }
        }

        // Push captured variables onto stack (as locals after parameters).
        // Read current values from shared frame (reference capture semantics).
        // IMPORTANT: Do NOT register them in the new SharedStackFrame — they must be
        // accessed through the parent chain to always read the latest values.
        size_t capturedCount = 0;
        if (lambda->capturedFrame) {
            for (size_t i = 0; i < lambda->capturedSlots.size(); ++i) {
                // Slot-based lookup avoids name collisions, allowing multiple
                // variables with the same name to coexist. MYT-612: a by-value
                // capture reads its snapshot.
                context.stackManager->push(lambda->capturedValue(i));
                capturedCount++;
            }
        }

        // Reserve additional local variable slots (for return-value temporaries etc).
        if (lambdaMetadata) {
            size_t pushedSlots = args.size() + capturedCount;
            if (lambdaMetadata->localCount > pushedSlots) {
                size_t additionalLocals = lambdaMetadata->localCount - pushedSlots;
                for (size_t i = 0; i < additionalLocals; ++i) {
                    context.stackManager->push(std::monostate{});
                }
            }
        }

        context.instructionPointer = lambdaStart - 1;
    }

    void ObjectExecutor::invokeValueObjectMethod(
        std::shared_ptr<value::ValueObject> valueObj,
        const std::string& methodName,
        std::span<const value::Value> args,
        size_t argCount)
    {
        auto classDef = valueObj->getClassDefinition();
        if (!classDef) {
            utils::ErrorLocationHelper::throwRuntimeError(context,
                "Value object has no class definition");
        }

        // Materialise the receiver as a temp ObjectInstance so the method body
        // gets the in-place mutation semantics that value-class tests rely on
        // (see inline_value_object_write_skip.mt — `this.n = this.n + 1` must
        // be visible within the call). The previous hot loop ran setField per
        // declared field; loadFromValueObject batch-copies the vector and
        // syncs fieldValues in one pass — no GC write barrier, no per-field
        // hashmap probes, no gcRegistered branch.
        auto tempInstance = value::ObjectInstancePool::getInstance().acquire(classDef);
        tempInstance->loadFromValueObject(*valueObj);

        // MYT-208: invokeInstanceMethod takes a Value receiver. Wrap the temp
        // shared_ptr in an OBJECT-tagged Value (always heap, never stack-
        // promoted — value-class temp instance lifetime is tied to shared_ptr).
        invokeInstanceMethod(value::Value(tempInstance), methodName, args, argCount);
    }

    void ObjectExecutor::invokeClasslessObjectMethod(
        const value::Value& receiver,
        const std::string& methodName,
        std::span<const value::Value> args)
    {
        // MYT-654, MYT-724: the four Object methods on an array or a promise are
        // answered by ClasslessObjectMethods, which the JIT shares (jit_call_method), so both
        // tiers give the same result. The name may be class-qualified
        // ("Object::toString") when the receiver's static type is Object.
        value::Value result;
        if (!utils::ClasslessObjectMethods::tryInvoke(receiver, methodName, args, environment, result))
        {
            utils::ErrorLocationHelper::throwUserException(context, environment, "RuntimeException",
                utils::ClasslessObjectMethods::notFoundMessage(receiver, methodName));
        }
        context.stackManager->push(std::move(result));
    }

    bool ObjectExecutor::tryDispatchSpecializedCollectionCall(
        const bytecode::BytecodeProgram::Instruction& instr)
    {
        if (instr.numOperands() < 2 || !context.stackManager) return false;

        const size_t argCount = static_cast<size_t>(instr.inlineOperands[1]);

        if (context.stackManager->size() <= argCount) return false;

        // Every call comes by here: nothing is copied before the store is known.
        const value::Value& receiver = context.stackManager->peekRef(argCount);
        if (!value::isAnyObject(receiver)) return false;

        auto* instance = value::asObjectInstanceRaw(receiver);
        if (!instance || !instance->getSpecializedCollection()) return false;

        const std::string methodName = runtimeTypes::klass::SignatureUtils::extractSimpleName(
            context.program->getConstantPool().getString(instr.inlineOperands[0]));
        if (!value::NativeStoreCall::accepts(*instance, methodName, argCount)) return false;

        value::Value objectValue = receiver;
        value::SmallArgsBuffer args(argCount);
        for (size_t i = argCount; i > 0; --i)
        {
            args[i - 1] = context.stackManager->pop();
        }
        context.stackManager->pop();

        // MYT-570: one dispatch for every path; accepts() above already
        // checked the intercept list.
        value::Value result;
        if (!value::NativeStoreCall::tryInvokeIntercepted(*instance, methodName, args.span(), environment.get(),
                                                          result))
        {
            // The script's method runs (NativeStoreCall.hpp): put the call back.
            context.stackManager->push(std::move(objectValue));
            for (size_t i = 0; i < argCount; ++i)
            {
                context.stackManager->push(std::move(args[i]));
            }
            return false;
        }
        context.stackManager->push(std::move(result));
        return true;
    }
}

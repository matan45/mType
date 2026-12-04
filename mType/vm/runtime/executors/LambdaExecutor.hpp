#pragma once
#include <cstddef>
#include <algorithm>
#include <memory>
#include <string>
#include "../context/ExecutionContext.hpp"
#include "../context/SharedStackFramePool.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime
{
    /**
     * Executes lambda-related opcodes
     * Handles LAMBDA (lambda value creation). Lambda *invocation* flows
     * through CALL_METHOD with the lambda value as receiver — the legacy
     * LAMBDA_INVOKE opcode was removed in MYT-B1 because the compiler
     * never emitted it.
     *
     * MYT-319: handleLambda is inlined here so MSVC v145 (no /GL) can inline
     * it through the dispatch switch's unique_ptr deref.
     */
    class LambdaExecutor
    {
    public:
        explicit LambdaExecutor(ExecutionContext& ctx) : context(ctx) {}
        ~LambdaExecutor() = default;

        inline void handleLambda(const bytecode::BytecodeProgram::Instruction& instr) {
            // Operands layout: [lambdaStart, paramCount, captureCount, parentLocalCount, functionNameIdx,
            //                   captureSlot1, ..., captureSlotN,
            //                   paramNameIdx1, ..., paramNameIdxN,
            //                   capturedNameIdx1, ..., capturedNameIdxN,
            //                   parentNameIdx1, parentSlot1, ...   (programs before MYT-612)
            //                   captureModeWord1, ...]            (MYT-612)
            size_t lambdaStart = instr.inlineOperands[0];
            size_t paramCount = instr.inlineOperands[1];
            size_t captureCount = instr.inlineOperands[2];
            size_t funcNameIdx = instr.operandAt(4);

            auto lambda = std::make_shared<BytecodeLambda>();
            lambda->instructionPointer = lambdaStart;
            lambda->parameterCount = paramCount;

            // MYT-197: intern the constant-pool string once at lambda creation;
            // every subsequent invocation just copies the 4-byte handle.
            lambda->functionName = context.program->internFrameName(
                context.program->getConstantPool().getString(funcNameIdx));

            const auto& pool = context.program->getConstantPool();
            const size_t paramNamesStart = 5 + captureCount;
            for (size_t i = 0; i < paramCount; ++i) {
                lambda->parameterNames.push_back(pool.getString(instr.operandAt(paramNamesStart + i)));
            }
            const size_t capturedNamesStart = paramNamesStart + paramCount;
            for (size_t i = 0; i < captureCount; ++i) {
                lambda->capturedNames.push_back(pool.getString(instr.operandAt(capturedNamesStart + i)));
            }
            readCaptureModes(instr, *lambda, capturedNamesStart + captureCount);

            captureClassContext(*lambda);
            lambda->capturedFrame = currentSharedFrame();
            captureVariables(instr, *lambda);

            context.stackManager->push(lambda);
        }

    private:
        // MYT-612: one bit per capture after the names (and after the parent
        // name/slot pairs older programs carry): set means by value. A program
        // compiled before has no such words: every capture is by reference.
        inline void readCaptureModes(const bytecode::BytecodeProgram::Instruction& instr,
                                     BytecodeLambda& lambda, size_t afterNames) const {
            const size_t captureCount = lambda.capturedNames.size();
            const size_t modesStart = afterNames + 2 * static_cast<size_t>(instr.operandAt(3));
            if (captureCount == 0 || instr.numOperands() <= modesStart) {
                return;
            }
            lambda.byValue.assign(captureCount, 0);
            for (size_t i = 0; i < captureCount; ++i) {
                const size_t word = modesStart + i / 64;
                if (word < instr.numOperands() && ((instr.operandAt(word) >> (i % 64)) & 1u) != 0) {
                    lambda.byValue[i] = 1;
                }
            }
        }

        // Class context for access modifier checks.
        // MYT-208: read class context from getThisInstanceRaw so stack-promoted
        // ctor frames still resolve creatingClassName. capturedThis stays
        // shared_ptr (lambdas outlive frames) and remains empty for
        // STACK_OBJECT-only frames — the escape analyzer rejects promotion
        // whenever a lambda captures the candidate, so this case shouldn't
        // arise in practice.
        inline void captureClassContext(BytecodeLambda& lambda) const {
            if (context.callStack.empty()) {
                return;
            }
            auto& currentFrame = context.callStack.back();
            if (auto* rawThis = currentFrame.getThisInstanceRaw()) {
                lambda.creatingClassName = rawThis->getClassDefinition()->getName();
                lambda.capturedThis = currentFrame.thisInstance;  // empty for STACK_OBJECT
            } else if (!currentFrame.definingClassName.empty()) {
                // Static method context - MYT-197: prefer the frame's
                // definingClassName over re-splitting the qualified name.
                lambda.creatingClassName = currentFrame.definingClassName;
            } else {
                const std::string& funcName = context.program->getFrameName(currentFrame.functionName);
                size_t colonPos = funcName.find("::");
                if (colonPos != std::string::npos) {
                    lambda.creatingClassName = funcName.substr(0, colonPos);
                }
            }
        }

        // The current function's shared frame, created on its first lambda.
        inline std::shared_ptr<SharedStackFrame> currentSharedFrame() {
            if (!context.callStack.empty() && context.callStack.back().sharedFrame) {
                return context.callStack.back().sharedFrame;
            }
            auto sharedFrame = makePooledFrame();
            if (!context.callStack.empty()) {
                context.callStack.back().sharedFrame = sharedFrame;
            }
            return sharedFrame;
        }

        // Records each captured slot and registers it, with its current value
        // and its name, in the shared frame (reference capture: setLocalByName
        // finds it there). A by-value capture also keeps that value as its
        // snapshot (MYT-612).
        inline void captureVariables(const bytecode::BytecodeProgram::Instruction& instr, BytecodeLambda& lambda) {
            const size_t captureCount = lambda.capturedNames.size();
            const size_t frameBase = context.callStack.empty() ? 0 : context.callStack.back().localBase;
            if (!lambda.byValue.empty()) {
                lambda.snapshot.assign(captureCount, value::Value(std::monostate{}));
            }
            for (size_t i = 0; i < captureCount; ++i) {
                const size_t varSlot = instr.operandAt(5 + i);
                lambda.capturedSlots.push_back(varSlot);
                const size_t stackPos = frameBase + varSlot;
                // A slot not yet on the stack registers as monostate, so the
                // name-to-slot mapping exists for later setLocalByName calls.
                const value::Value current = stackPos < context.stackManager->size()
                    ? (*context.stackManager)[stackPos] : value::Value(std::monostate{});
                lambda.capturedFrame->setLocal(lambda.capturedNames[i], varSlot, current);
                if (lambda.isCapturedByValue(i)) {
                    lambda.snapshot[i] = current;
                }
            }
        }

        ExecutionContext& context;
    };
}

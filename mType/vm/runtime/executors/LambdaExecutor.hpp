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
            context.stackManager->push(create(*context.program, instr, nullptr));
        }

        // `locals` are the variables of the frame when they are not on the
        // operand stack: those of compiled code.
        inline std::shared_ptr<BytecodeLambda> create(const bytecode::BytecodeProgram& program,
                                                      const bytecode::BytecodeProgram::Instruction& instr,
                                                      const value::Value* locals) {
            // Operands layout: [lambdaStart, paramCount, captureCount, interface, functionNameIdx,
            //                   captureSlot1, ..., captureSlotN,
            //                   paramNameIdx1, ..., paramNameIdxN,
            //                   capturedNameIdx1, ..., capturedNameIdxN,
            //                   captureModeWord1, ...]            (MYT-612)
            // `interface` is a position in the program's LambdaInterfaceTable.
            size_t lambdaStart = instr.inlineOperands[0];
            size_t paramCount = instr.inlineOperands[1];
            size_t captureCount = instr.inlineOperands[2];
            size_t funcNameIdx = instr.operandAt(4);

            auto lambda = std::make_shared<BytecodeLambda>();
            lambda->instructionPointer = lambdaStart;
            lambda->parameterCount = paramCount;
            // MYT-636: lambdaStart is an offset into this program.
            lambda->definingProgram = &program;
            lambda->definingProgramId = program.id();
            lambda->definingProgramIndex = context.callStack.empty() ? 0 : context.callStack.back().programIndex;
            lambda->interfaceType = program.lambdaInterfaces().at(instr.operandAt(3));

            // MYT-197: intern the constant-pool string once at lambda creation;
            // every subsequent invocation just copies the 4-byte handle.
            lambda->functionName = program.internFrameName(
                program.getConstantPool().getString(funcNameIdx));

            const auto& pool = program.getConstantPool();
            const size_t paramNamesStart = 5 + captureCount;
            for (size_t i = 0; i < paramCount; ++i) {
                lambda->parameterNames.push_back(pool.getString(instr.operandAt(paramNamesStart + i)));
            }
            const size_t capturedNamesStart = paramNamesStart + paramCount;
            for (size_t i = 0; i < captureCount; ++i) {
                lambda->capturedNames.push_back(pool.getString(instr.operandAt(capturedNamesStart + i)));
            }
            readCaptureModes(instr, *lambda, capturedNamesStart + captureCount);

            captureClassContext(program, *lambda);
            captureTypeArguments(*lambda);
            lambda->capturedFrame = currentSharedFrame();
            captureVariables(instr, *lambda, locals);

            return lambda;
        }

    private:
        // MYT-612: one bit per capture after the names: set means by value.
        inline void readCaptureModes(const bytecode::BytecodeProgram::Instruction& instr,
                                     BytecodeLambda& lambda, size_t modesStart) const {
            const size_t captureCount = lambda.capturedNames.size();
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
        inline void captureClassContext(const bytecode::BytecodeProgram& program, BytecodeLambda& lambda) const {
            if (context.callStack.empty()) {
                return;
            }
            auto& currentFrame = context.callStack.back();
            auto* rawThis = currentFrame.getThisInstanceRaw();
            if (rawThis) {
                lambda.capturedThis = currentFrame.thisInstance;  // empty for STACK_OBJECT
            }
            if (!currentFrame.definingClassName.empty()) {
                // The class whose code creates the lambda, not the class of
                // `this`: a lambda in an inherited method may use the
                // private members of the class that declares the method.
                lambda.creatingClassName = currentFrame.definingClassName;
            } else if (rawThis) {
                lambda.creatingClassName = rawThis->getClassDefinition()->getName();
            } else {
                const std::string& funcName = program.getFrameName(currentFrame.functionName);
                size_t colonPos = funcName.find("::");
                if (colonPos != std::string::npos) {
                    lambda.creatingClassName = funcName.substr(0, colonPos);
                }
            }
        }

        // A nested lambda takes the ones the lambda around it keeps.
        inline void captureTypeArguments(BytecodeLambda& lambda) const {
            if (context.callStack.empty()) {
                return;
            }
            const auto& creator = context.callStack.back();
            if (creator.typeArgBindings && !creator.typeArgBindings->empty()) {
                lambda.typeArgBindings = std::make_shared<const TypeArgMap>(*creator.typeArgBindings);
            } else if (creator.originatingLambda) {
                lambda.typeArgBindings = creator.originatingLambda->typeArgBindings;
            }
        }

        // The current function's shared frame, created on its first lambda.
        inline std::shared_ptr<SharedStackFrame> currentSharedFrame() {
            if (!context.callStack.empty() && context.callStack.back().sharedFrame) {
                return context.callStack.back().sharedFrame.shared();
            }
            auto sharedFrame = makePooledFrame();
            if (!context.callStack.empty()) {
                context.callStack.back().sharedFrame = sharedFrame;
            }
            return sharedFrame;
        }

        // Records where each captured variable lives: its slot in the shared
        // frame of the function that declared it. A by-value capture keeps
        // the variable's current value as its snapshot instead (MYT-612).
        inline void captureVariables(const bytecode::BytecodeProgram::Instruction& instr, BytecodeLambda& lambda,
                                     const value::Value* locals) {
            const size_t captureCount = lambda.capturedNames.size();
            const BytecodeLambda* creator = context.callStack.empty()
                ? nullptr : context.callStack.back().originatingLambda.get();
            if (!lambda.byValue.empty()) {
                lambda.snapshot.assign(captureCount, value::Value(std::monostate{}));
            }
            lambda.capturedSlots.reserve(captureCount);
            for (size_t i = 0; i < captureCount; ++i) {
                const size_t varSlot = instr.operandAt(5 + i);
                // MYT-622: a variable the creating lambda itself captured.
                const bool outerCapture = creator && varSlot >= creator->parameterCount &&
                    varSlot - creator->parameterCount < creator->capturedSlots.size();
                if (outerCapture && captureOuterVariable(lambda, i, *creator, varSlot - creator->parameterCount)) {
                    continue;
                }
                const value::Value current = outerCapture
                    ? creator->capturedValue(varSlot - creator->parameterCount)
                    : locals ? locals[varSlot] : currentLocalValue(*lambda.capturedFrame, varSlot);
                if (locals && lambda.capturedNames[i] == "this" && value::isObject(current)) {
                    lambda.capturedThis = value::asObject(current);  // a compiled frame has none
                }
                lambda.capturedSlots.push_back(varSlot);
                lambda.capturedFrame->setLocal(lambda.capturedNames[i], varSlot, current);
                if (lambda.isCapturedByValue(i)) {
                    lambda.snapshot[i] = current;
                }
            }
        }

        // The value of the creating frame's local `varSlot`. Once the frame
        // has a shared frame, that holds it: a lambda's store goes there
        // only, so registering the stack copy again dropped the store
        // (MYT-622). A slot the shared frame does not hold yet is read from
        // the stack; one not on the stack yet registers as monostate.
        inline value::Value currentLocalValue(const SharedStackFrame& sharedFrame, size_t varSlot) const {
            value::Value shared = sharedFrame.getLocal(varSlot);
            if (!value::isVoid(shared)) {
                return shared;
            }
            const size_t frameBase = context.callStack.empty() ? 0 : context.callStack.back().localBase;
            const size_t stackPos = frameBase + varSlot;
            return stackPos < context.stackManager->size()
                ? (*context.stackManager)[stackPos] : value::Value(std::monostate{});
        }

        // MYT-622: capture `i` is a variable the creating lambda holds by
        // reference as its capture `outer`. It stays in the frame of the
        // function that declared it, so the new lambda points there too:
        // registering a copy in the creating lambda's own frame cut the new
        // lambda's stores off from that function (and from the creating
        // lambda). Returns false when the creating lambda holds the variable
        // by value; the caller then registers a copy, as nothing stores to it.
        inline bool captureOuterVariable(BytecodeLambda& lambda, size_t i,
                                         const BytecodeLambda& creator, size_t outer) const {
            if (lambda.isCapturedByValue(i)) {
                lambda.capturedSlots.push_back(creator.capturedSlots[outer]);
                lambda.snapshot[i] = creator.capturedValue(outer);
                return true;
            }
            if (creator.isCapturedByValue(outer)) {
                return false;
            }
            if (lambda.captureOwners.empty()) {
                lambda.captureOwners.resize(lambda.capturedNames.size());
            }
            lambda.captureOwners[i] = outer < creator.captureOwners.size() && creator.captureOwners[outer]
                ? creator.captureOwners[outer] : creator.capturedFrame;
            lambda.capturedSlots.push_back(creator.capturedSlots[outer]);
            return true;
        }

        ExecutionContext& context;
    };
}

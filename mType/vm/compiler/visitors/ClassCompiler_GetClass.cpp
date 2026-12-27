#include "ClassCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "ElementRead.hpp"
#include "../types/GetClassIntrinsic.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"

// MYT-547: getClass() as a built-in (types/GetClassIntrinsic.hpp). The
// receiver is the native's argument: whatever the receiver is (an object, a
// value object, a primitive, an array, a lambda), no method is dispatched.
namespace vm::compiler::visitors
{
    namespace
    {
        void emitGetClassMirror(CompilerContext& ctx, ast::ASTNode* node)
        {
            size_t nameIndex = ctx.program.getConstantPool().addString(types::GetClassIntrinsic::NATIVE);
            ctx.emitter.emitWithLocation(bytecode::OpCode::CALL, static_cast<uint64_t>(nameIndex), 1u, node);
        }
    }

    void ClassCompiler::compileGetClassCall(ast::MethodCallNode* node)
    {
        types::GetClassIntrinsic::requireReflectionLibrary(*ctx.env, node->getLocation());

        // As for any method call: a nullable receiver needs `?.` or a check.
        const bool safe = node->getIsSafe();
        if (!safe && !isReceiverNonNullable(node->getObject()))
        {
            throw errors::TypeException(
                "Cannot call method 'getClass' on nullable receiver. "
                "Add a null check (if (x != null) { ... }) or change the receiver's declared type to non-nullable.",
                node->getLocation());
        }

        ElementRead::setTakesNull(node->getObject(), safe);
        ctx.pushExpectedTypeContext(types::ExpectedTypeContext::none());
        ctx.typeInference.goDownTo(node->getObject());
        node->getObject()->accept(ctx.visitor);
        ctx.popExpectedTypeContext();

        // MYT-374: `x?.getClass()` is null when x is.
        size_t safeJumpNull = 0;
        if (safe)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);
            safeJumpNull = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_NULL, node);
        }
        emitGetClassMirror(ctx, node);
        if (safe)
        {
            size_t safeEndJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP, node);
            ctx.emitter.patchJump(safeJumpNull);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
            ctx.emitter.patchJump(safeEndJump);
        }
    }

    bool ClassCompiler::tryCompileSuperGetClass(ast::SuperMethodCallNode* node)
    {
        if (node->getMethodName() != types::GetClassIntrinsic::METHOD || !node->getArguments().empty() ||
            !ctx.inInstanceMethod)
        {
            return false;
        }
        const size_t thisSlot =
            ctx.variableTracker.resolveLocal("this", ctx.functionFrameManager.currentFrame().localStartSlot);
        if (thisSlot == SIZE_MAX)
        {
            return false;
        }
        types::GetClassIntrinsic::requireReflectionLibrary(*ctx.env, node->getLocation());
        // As in Java, super.getClass() is this object's runtime class
        // (Object.getClass is final, so no ancestor answers differently).
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(thisSlot), node);
        emitGetClassMirror(ctx, node);
        return true;
    }
}

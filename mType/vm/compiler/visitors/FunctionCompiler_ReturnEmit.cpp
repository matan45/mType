#include "FunctionCompiler.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/functions/ReturnNode.hpp"

namespace vm::compiler::visitors
{
    void FunctionCompiler::emitBareReturnValue(ast::ReturnNode* node)
    {
        // MYT-112: bare `return;` in a constructor returns `this` (slot 0),
        // mirroring the implicit end-of-body return emitted by MethodCompilerHelper.
        if (ctx.functionFrameManager.isInFunction() && ctx.functionFrameManager.currentFrame().isConstructor)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, 0u, node);
            return;
        }
        // An async function's null is wrapped in a Promise like any value.
        ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
    }
}

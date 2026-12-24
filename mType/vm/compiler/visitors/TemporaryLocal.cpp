#include "TemporaryLocal.hpp"
#include <cstdint>
#include <utility>

namespace vm::compiler::visitors
{
    TemporaryLocal::TemporaryLocal(CompilerContext& context, std::string localName, ast::ASTNode* node)
        : ctx(context), name(std::move(localName)), site(node)
    {
        ctx.variableTracker.declareLocal(name, value::ValueType::OBJECT, "");
        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
        const size_t frameStart =
            ctx.functionFrameManager.isInFunction() ? ctx.functionFrameManager.currentFrame().localStartSlot : 0;
        slot = ctx.variableTracker.getNextLocalSlot() - 1 - frameStart;
    }

    TemporaryLocal::~TemporaryLocal()
    {
        ctx.variableTracker.releaseLastLocal(name);
    }

    void TemporaryLocal::store() const
    {
        emit(bytecode::OpCode::STORE_LOCAL);
    }

    void TemporaryLocal::load() const
    {
        emit(bytecode::OpCode::LOAD_LOCAL);
    }

    void TemporaryLocal::emit(bytecode::OpCode opcode) const
    {
        ctx.emitter.emitWithLocation(opcode, static_cast<uint64_t>(slot), site);
    }
}

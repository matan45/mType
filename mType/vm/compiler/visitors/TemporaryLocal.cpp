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
        emit(bytecode::OpCode::STORE_LOCAL, site);
    }

    void TemporaryLocal::keep() const
    {
        store();
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, site);
    }

    void TemporaryLocal::load() const
    {
        loadAt(site);
    }

    void TemporaryLocal::loadAt(ast::ASTNode* node) const
    {
        emit(bytecode::OpCode::LOAD_LOCAL, node);
    }

    void TemporaryLocal::emit(bytecode::OpCode opcode, ast::ASTNode* node) const
    {
        ctx.emitter.emitWithLocation(opcode, static_cast<uint64_t>(slot), node);
    }
}

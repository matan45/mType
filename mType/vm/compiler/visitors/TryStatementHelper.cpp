#include "TryStatementHelper.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    TryStatementHelper::TryStatementHelper(CompilerContext& context)
        : ctx(context), exits(context)
    {
    }

    value::Value TryStatementHelper::compileTry(ast::TryNode* node)
    {
        auto* finallyBlock = dynamic_cast<ast::BlockNode*>(node->getFinallyBlock());
        std::optional<FinallyLocals> locals;
        std::optional<control::ExceptionContextManager::FinallyEntry> entry;
        if (finallyBlock)
        {
            locals.emplace(ctx, finallyBlock);
            entry = {locals->exit.getSlot(), locals->result.getSlot(), locals->thrown.getSlot(),
                     hasLoop(finallyBlock), {}, {}};
        }

        ctx.exceptionManager.enterTry({ctx.program.getCurrentOffset(),
                                       ctx.loopManager.getCurrentStackScopeDepth(), std::move(entry)});
        const uint32_t nestingLevel = ctx.exceptionManager.getNestingLevel();
        ctx.emitter.emitWithLocation(bytecode::OpCode::TRY_BEGIN, node);

        std::vector<size_t> endJumps;
        const Region body = compileInScope(node->getTryBlock());
        compileEnd(node, endJumps);
        ctx.emitter.emitWithLocation(bytecode::OpCode::TRY_END, node);

        // Exceptions of the catch blocks run the finally block too.
        std::vector<Region> regions{body};
        for (const auto& clause : node->getCatchBlocks())
        {
            regions.push_back(compileCatch(clause.get(), body, nestingLevel));
            compileEnd(clause.get(), endJumps);
        }

        const auto context = ctx.exceptionManager.exitTry();
        if (finallyBlock)
        {
            const size_t finallyOffset = compileFinally(finallyBlock, *context.finallyEntry, *locals);
            for (const Region& region : regions)
            {
                addHandler({region.start, region.end, SIZE_MAX, finallyOffset, "", nestingLevel});
            }
        }
        for (const size_t jump : endJumps)
        {
            ctx.emitter.patchJump(jump);
        }
        return std::monostate{};
    }

    TryStatementHelper::Region TryStatementHelper::compileInScope(ast::ASTNode* block)
    {
        const size_t start = ctx.program.getCurrentOffset();
        ctx.variableTracker.beginScope();
        block->accept(ctx.visitor);
        ctx.variableTracker.endScope();
        ctx.globalRegistry.removeVariablesOutOfScope(ctx.variableTracker.getCurrentScopeDepth());
        return {start, ctx.program.getCurrentOffset()};
    }

    void TryStatementHelper::compileEnd(ast::ASTNode* block, std::vector<size_t>& endJumps)
    {
        auto* finallyAround = ctx.exceptionManager.currentFinally();
        if (finallyAround)
        {
            exits.enterFinally(*finallyAround, control::TryExit::NEXT, block);
            return;
        }
        endJumps.push_back(ctx.emitter.emitJump(bytecode::OpCode::JUMP));
    }

    TryStatementHelper::Region TryStatementHelper::compileCatch(ast::CatchNode* clause, const Region& body,
                                                                uint32_t nestingLevel)
    {
        requireException(clause);
        const std::string& exceptionType = clause->getExceptionType();
        const size_t catchOffset = ctx.program.getCurrentOffset();
        const auto typeIndex = static_cast<uint64_t>(ctx.program.getConstantPool().addString(exceptionType));
        ctx.emitter.emitWithLocation(bytecode::OpCode::CATCH, typeIndex,
                                     static_cast<uint64_t>(ctx.loopManager.getCurrentStackScopeDepth()), clause);

        ctx.variableTracker.beginScope();
        const size_t slot = declareCatchVariable(clause);
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL, static_cast<uint64_t>(slot), clause);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, clause);

        const size_t start = ctx.program.getCurrentOffset();
        clause->getBody()->accept(ctx.visitor);
        const size_t end = ctx.program.getCurrentOffset();

        ctx.variableTracker.endScope();
        ctx.globalRegistry.removeVariablesOutOfScope(ctx.variableTracker.getCurrentScopeDepth());
        addHandler({body.start, body.end, catchOffset, SIZE_MAX, exceptionType, nestingLevel,
                    clause->getVariableName(), slot});
        return {start, end};
    }

    // The type of a catch clause is Exception or inherits from it.
    void TryStatementHelper::requireException(ast::CatchNode* clause) const
    {
        using ::types::TypeConversionUtils;
        const auto classRegistry = ctx.env->getClassRegistry();
        // MYT-498: a generic type ("Err<Tag>") is registered as Err.
        auto candidate = classRegistry->findClass(TypeConversionUtils::extractBaseTypeName(clause->getExceptionType()));
        if (!candidate)
        {
            throw errors::TypeException(
                "Cannot catch undefined type '" + clause->getExceptionType() + "'. "
                "Catch type must be a class that exists in the environment.",
                clause->getLocation()
            );
        }
        while (candidate && candidate->getName() != "Exception")
        {
            candidate = candidate->hasParentClass()
                ? classRegistry->findClass(TypeConversionUtils::extractBaseTypeName(candidate->getParentClassName()))
                : nullptr;
        }
        if (!candidate)
        {
            throw errors::TypeException(
                "Cannot catch type '" + clause->getExceptionType() + "'. "
                "Catch blocks can only catch Exception or classes that inherit from Exception.",
                clause->getLocation()
            );
        }
    }

    // A local (LOAD_LOCAL) at the top level too: it is not in globalRegistry.
    size_t TryStatementHelper::declareCatchVariable(ast::CatchNode* clause)
    {
        ctx.variableTracker.declareLocal(clause->getVariableName(), value::ValueType::OBJECT,
                                         clause->getExceptionType());
        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
        const size_t slot = ctx.variableTracker.getNextLocalSlot() - 1;
        return ctx.functionFrameManager.isInFunction()
            ? slot - ctx.functionFrameManager.currentFrame().localStartSlot
            : slot;
    }

    void TryStatementHelper::addHandler(const bytecode::ExceptionTableEntry& handler)
    {
        const std::string functionName = ctx.functionFrameManager.getCurrentFunctionName();
        if (functionName.empty())
        {
            ctx.program.getGlobalExceptionTable().addEntry(handler);
            return;
        }
        // Registered before its body compiles.
        auto* metadata = const_cast<bytecode::BytecodeProgram::FunctionMetadata*>(
            ctx.program.getFunction(functionName));
        if (metadata)
        {
            metadata->exceptionTable.addEntry(handler);
        }
    }
}

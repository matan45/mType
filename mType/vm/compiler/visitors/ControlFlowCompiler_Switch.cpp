#include "ControlFlowCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>
#include "CaseSubject.hpp"
#include "ElementRead.hpp"
#include "StatementCleanup.hpp"
#include "../validation/DuplicateCaseCheck.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../constants/SecurityConstants.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"

// Switch statements (moved out of ControlFlowCompiler.cpp by MYT-612). A
// switch whose cases are all string literals lowers to one SWITCH_STRING
// table; any other switch compares the stored value with each case in turn
// (CaseSubject::emitComparison, JUMP_IF_TRUE).
namespace vm::compiler::visitors
{
    namespace
    {
        // The labels of the cases, without `default`.
        std::vector<ast::ASTNode*> labelsOf(const ast::SwitchNode& node)
        {
            std::vector<ast::ASTNode*> labels;
            for (const auto& caseNode : node.getCases())
            {
                if (auto* regularCase = dynamic_cast<ast::CaseNode*>(caseNode.get()))
                {
                    labels.push_back(regularCase->getValue());
                }
            }
            return labels;
        }

        // The number of string-literal cases when every non-default case is
        // one (the SWITCH_STRING lowering); 0 otherwise.
        size_t stringLiteralCaseCount(const std::vector<std::unique_ptr<ast::ASTNode>>& cases)
        {
            size_t count = 0;
            for (const auto& caseNode : cases)
            {
                if (dynamic_cast<ast::DefaultCaseNode*>(caseNode.get()))
                {
                    continue;
                }
                auto* regularCase = dynamic_cast<ast::CaseNode*>(caseNode.get());
                if (!regularCase || !dynamic_cast<ast::StringNode*>(regularCase->getValue()))
                {
                    return 0;
                }
                ++count;
            }
            return count;
        }
    }

    value::Value ControlFlowCompiler::compileSwitch(ast::SwitchNode* node)
    {
        // Capture the entry offset before the switch expression so compileBreak
        // can resolve break targets by nesting order (MYT-382). This is the
        // smallest possible offset for the switch, which is strictly safe.
        ctx.switchManager.enterSwitch(ctx.program.getCurrentOffset(), ctx.loopManager.getCurrentStackScopeDepth());

        // Compile switch expression
        ElementRead::setTakesNull(node->getExpression(), true);
        node->getExpression()->accept(ctx.visitor);
        CaseSubject(ctx, node).requireComparable(labelsOf(*node));
        validation::DuplicateCaseCheck::requireDistinct(*node);

        // The cases share one scope.
        ctx.variableTracker.beginScope();
        ctx.nullNarrowing.enterJump(types::NullNarrowingTracker::Jump::Kind::Switch);
        const size_t stringCaseCount = stringLiteralCaseCount(node->getCases());
        // Two operands a case, after the default target and the count.
        if (stringCaseCount > 0 && 2 + 2 * stringCaseCount <= constants::security::MAX_OPERANDS_PER_INSTR)
        {
            compileStringSwitch(node, stringCaseCount);
        }
        else
        {
            compileValueSwitch(node);
        }
        ctx.nullNarrowing.join(ctx.nullNarrowing.exitJump().breaks);
        ctx.variableTracker.endScope();
        return std::monostate{};
    }

    void ControlFlowCompiler::compileStringSwitch(ast::SwitchNode* node, size_t stringCaseCount)
    {
        const auto& cases = node->getCases();
        std::vector<size_t> targetOperandByCase(cases.size(), SIZE_MAX);
        size_t defaultCaseIndex = SIZE_MAX;
        const size_t switchOffset = emitStringSwitchTable(node, stringCaseCount, targetOperandByCase,
                                                          defaultCaseIndex);
        const types::NullFlowState selected = enterCases();

        for (size_t i = 0; i < cases.size(); ++i)
        {
            const size_t bodyStart = ctx.program.getCurrentOffset();
            if (i == defaultCaseIndex)
            {
                auto& switchInstr = ctx.program.getMutableInstruction(switchOffset);
                switchInstr.setOperandAt(0, static_cast<uint64_t>(bodyStart));
            }
            else if (targetOperandByCase[i] != SIZE_MAX)
            {
                auto& switchInstr = ctx.program.getMutableInstruction(switchOffset);
                switchInstr.setOperandAt(targetOperandByCase[i],
                                         static_cast<uint64_t>(bodyStart));
            }

            compileCaseBody(cases[i].get(), selected);
        }

        const size_t endOffset = ctx.program.getCurrentOffset();
        if (defaultCaseIndex == SIZE_MAX)
        {
            ctx.nullNarrowing.join(selected);
            auto& switchInstr = ctx.program.getMutableInstruction(switchOffset);
            switchInstr.setOperandAt(0, static_cast<uint64_t>(endOffset));
        }

        for (size_t breakJump : ctx.switchManager.getBreakJumps()) {
            ctx.emitter.patchJump(breakJump);
        }

        ctx.switchManager.exitSwitch();
    }

    // Emits SWITCH_STRING with every target 0 (patched by the caller once
    // the bodies are placed) and returns its offset.
    size_t ControlFlowCompiler::emitStringSwitchTable(ast::SwitchNode* node, size_t stringCaseCount,
                                                      std::vector<size_t>& targetOperandByCase,
                                                      size_t& defaultCaseIndex)
    {
        const auto& cases = node->getCases();
        std::vector<uint64_t> operands;
        operands.reserve(2 + stringCaseCount * 2);
        operands.push_back(0); // default/end target, patched after bodies.
        operands.push_back(static_cast<uint64_t>(stringCaseCount));

        size_t stringOrdinal = 0;
        for (size_t i = 0; i < cases.size(); ++i)
        {
            if (dynamic_cast<ast::DefaultCaseNode*>(cases[i].get()))
            {
                defaultCaseIndex = i;
                continue;
            }

            auto* regularCase = dynamic_cast<ast::CaseNode*>(cases[i].get());
            auto* stringValue = dynamic_cast<ast::StringNode*>(regularCase->getValue());
            const size_t stringIndex =
                ctx.program.getConstantPool().addString(stringValue->getValue());
            operands.push_back(static_cast<uint64_t>(stringIndex));
            targetOperandByCase[i] = 3 + stringOrdinal * 2;
            operands.push_back(0); // case body target, patched below.
            ++stringOrdinal;
        }

        const size_t switchOffset = ctx.program.getCurrentOffset();
        ctx.emitter.emitWithLocation(bytecode::OpCode::SWITCH_STRING, operands, node);
        return switchOffset;
    }

    void ControlFlowCompiler::compileValueSwitch(ast::SwitchNode* node)
    {
        const auto& cases = node->getCases();
        size_t defaultBodyStart = SIZE_MAX;
        size_t defaultCaseIndex = SIZE_MAX;

        CaseSubject subject(ctx, node);
        subject.store(labelsOf(*node));
        const std::vector<size_t> caseBodyStarts = emitCaseComparisons(node, subject, defaultCaseIndex);

        size_t jumpToDefaultOrEnd = ctx.emitter.emitJump(bytecode::OpCode::JUMP);
        const types::NullFlowState selected = enterCases();

        // Second pass: compile case bodies
        for (size_t i = 0; i < cases.size(); ++i) {
            if (caseBodyStarts[i] != SIZE_MAX) {
                ctx.emitter.patchJump(caseBodyStarts[i]);
            }

            if (i == defaultCaseIndex) {
                defaultBodyStart = ctx.program.getCurrentOffset();
            }

            // Compile case statements
            compileCaseBody(cases[i].get(), selected);
        }

        size_t implicitEndJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP);

        // Patch jump to default or end
        ctx.emitter.patchJump(jumpToDefaultOrEnd);
        if (defaultBodyStart != SIZE_MAX) {
            ctx.emitter.emitWithLocation(bytecode::OpCode::JUMP, static_cast<uint64_t>(defaultBodyStart), node);
        }
        else {
            ctx.nullNarrowing.join(selected);
        }

        // Patch all break jumps
        ctx.emitter.patchJump(implicitEndJump);
        for (size_t breakJump : ctx.switchManager.getBreakJumps()) {
            ctx.emitter.patchJump(breakJump);
        }

        ctx.switchManager.exitSwitch();
    }

    // First pass: one comparison and conditional jump per case. Returns the
    // jump of each case (SIZE_MAX for the default case).
    std::vector<size_t> ControlFlowCompiler::emitCaseComparisons(ast::SwitchNode* node, const CaseSubject& subject,
                                                                 size_t& defaultCaseIndex)
    {
        const auto& cases = node->getCases();
        std::vector<size_t> caseBodyStarts;
        for (size_t i = 0; i < cases.size(); ++i) {
            if (dynamic_cast<ast::DefaultCaseNode*>(cases[i].get())) {
                defaultCaseIndex = i;
                caseBodyStarts.push_back(SIZE_MAX);
            } else if (auto* regularCase = dynamic_cast<ast::CaseNode*>(cases[i].get())) {
                subject.emitComparison(regularCase->getValue(), regularCase);
                size_t jumpToCaseBody = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_TRUE);
                caseBodyStarts.push_back(jumpToCaseBody);
            }
        }
        return caseBodyStarts;
    }

    // The state each case is entered with; the first one has none above it.
    types::NullFlowState ControlFlowCompiler::enterCases()
    {
        types::NullFlowState selected = ctx.nullNarrowing.state();
        ctx.nullNarrowing.setState(types::NullFlowState::unreachable());
        return selected;
    }

    void ControlFlowCompiler::compileCaseBody(ast::ASTNode* caseNode, const types::NullFlowState& selected)
    {
        ctx.nullNarrowing.join(selected);
        const std::vector<std::unique_ptr<ast::ASTNode>>* statements = nullptr;
        if (auto* defaultCase = dynamic_cast<ast::DefaultCaseNode*>(caseNode)) {
            statements = &defaultCase->getStatements();
        } else if (auto* regularCase = dynamic_cast<ast::CaseNode*>(caseNode)) {
            statements = &regularCase->getStatements();
        }
        if (!statements) {
            return;
        }

        for (const auto& stmt : *statements) {
            statementCleanup::compileStatement(ctx, stmt.get());
        }
        // A variable declared with a type is known in the cases that follow
        // (DefiniteAssignmentPass checks its reads there).
        ctx.variableTracker.hideInferredLocals();
    }
}

#include "ControlFlowCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>
#include "StatementCleanup.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../constants/SecurityConstants.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

// Switch statements (moved out of ControlFlowCompiler.cpp by MYT-612, which
// added the case-label check). A switch whose cases are all string literals
// lowers to one SWITCH_STRING table; any other switch compares the stored
// value with each case in turn (EQ, JUMP_IF_TRUE).
namespace vm::compiler::visitors
{
    namespace
    {
        bool isPrimitiveType(value::ValueType type)
        {
            return type == value::ValueType::INT || type == value::ValueType::FLOAT ||
                   type == value::ValueType::BOOL || type == value::ValueType::STRING;
        }

        bool isNumericType(value::ValueType type)
        {
            return type == value::ValueType::INT || type == value::ValueType::FLOAT;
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
        ctx.switchManager.enterSwitch(ctx.program.getCurrentOffset());

        validateCaseLabels(node);

        // Compile switch expression
        node->getExpression()->accept(ctx.visitor);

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
        return std::monostate{};
    }

    // MYT-612: a case label of a primitive type must be comparable with a
    // switch expression of a primitive type (the same types, or int with
    // float), as for `==`. `case 1:` on a bool switch compiled and matched
    // only through the run-time rule `true == 1`, which is gone.
    void ControlFlowCompiler::validateCaseLabels(ast::SwitchNode* node) const
    {
        const value::ValueType switchType = ctx.typeInference.inferExpressionType(node->getExpression());
        if (!isPrimitiveType(switchType))
        {
            return;
        }
        for (const auto& caseNode : node->getCases())
        {
            auto* regularCase = dynamic_cast<ast::CaseNode*>(caseNode.get());
            if (!regularCase)
            {
                continue;
            }
            const value::ValueType caseType = ctx.typeInference.inferExpressionType(regularCase->getValue());
            if (!isPrimitiveType(caseType) || caseType == switchType ||
                (isNumericType(caseType) && isNumericType(switchType)))
            {
                continue;
            }
            throw errors::TypeException(
                "Switch case value of type " + ::types::TypeConversionUtils::getTypeDisplayName(caseType) +
                " cannot match a switch on " + ::types::TypeConversionUtils::getTypeDisplayName(switchType),
                regularCase->getLocation());
        }
    }

    void ControlFlowCompiler::compileStringSwitch(ast::SwitchNode* node, size_t stringCaseCount)
    {
        const auto& cases = node->getCases();
        std::vector<size_t> targetOperandByCase(cases.size(), SIZE_MAX);
        size_t defaultCaseIndex = SIZE_MAX;
        const size_t switchOffset = emitStringSwitchTable(node, stringCaseCount, targetOperandByCase,
                                                          defaultCaseIndex);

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

            compileCaseBody(cases[i].get());
        }

        const size_t endOffset = ctx.program.getCurrentOffset();
        if (defaultCaseIndex == SIZE_MAX)
        {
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

        ctx.variableTracker.beginScope();
        const size_t switchValueSlot = storeSwitchValue(node);
        const std::vector<size_t> caseBodyStarts = emitCaseComparisons(node, switchValueSlot, defaultCaseIndex);

        size_t jumpToDefaultOrEnd = ctx.emitter.emitJump(bytecode::OpCode::JUMP);

        // Second pass: compile case bodies
        for (size_t i = 0; i < cases.size(); ++i) {
            if (caseBodyStarts[i] != SIZE_MAX) {
                ctx.emitter.patchJump(caseBodyStarts[i]);
            }

            if (i == defaultCaseIndex) {
                defaultBodyStart = ctx.program.getCurrentOffset();
            }

            // Compile case statements
            compileCaseBody(cases[i].get());
        }

        size_t implicitEndJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP);

        // Patch jump to default or end
        ctx.emitter.patchJump(jumpToDefaultOrEnd);
        if (defaultBodyStart != SIZE_MAX) {
            ctx.emitter.emitWithLocation(bytecode::OpCode::JUMP, static_cast<uint64_t>(defaultBodyStart), node);
        }

        // Patch all break jumps
        ctx.emitter.patchJump(implicitEndJump);
        for (size_t breakJump : ctx.switchManager.getBreakJumps()) {
            ctx.emitter.patchJump(breakJump);
        }

        ctx.switchManager.exitSwitch();
        ctx.variableTracker.endScope();
    }

    // Stores the switch value (already on the stack) in a hidden local and
    // returns its frame-relative slot.
    size_t ControlFlowCompiler::storeSwitchValue(ast::SwitchNode* node)
    {
        ctx.variableTracker.declareLocal("$switch_val", value::ValueType::VOID);
        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());
        size_t switchValueSlot = ctx.variableTracker.getNextLocalSlot() - 1;
        if (ctx.functionFrameManager.isInFunction()) {
            switchValueSlot -= ctx.functionFrameManager.currentFrame().localStartSlot;
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::STORE_LOCAL,
                                     static_cast<uint64_t>(switchValueSlot), node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
        return switchValueSlot;
    }

    // First pass: one comparison and conditional jump per case. Returns the
    // jump of each case (SIZE_MAX for the default case).
    std::vector<size_t> ControlFlowCompiler::emitCaseComparisons(ast::SwitchNode* node, size_t switchValueSlot,
                                                                 size_t& defaultCaseIndex)
    {
        const auto& cases = node->getCases();
        std::vector<size_t> caseBodyStarts;
        for (size_t i = 0; i < cases.size(); ++i) {
            if (dynamic_cast<ast::DefaultCaseNode*>(cases[i].get())) {
                defaultCaseIndex = i;
                caseBodyStarts.push_back(SIZE_MAX);
            } else if (auto* regularCase = dynamic_cast<ast::CaseNode*>(cases[i].get())) {
                ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL,
                                             static_cast<uint64_t>(switchValueSlot), regularCase);
                regularCase->getValue()->accept(ctx.visitor);
                ctx.emitter.emitWithLocation(bytecode::OpCode::EQ, regularCase);
                size_t jumpToCaseBody = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_TRUE);
                caseBodyStarts.push_back(jumpToCaseBody);
            }
        }
        return caseBodyStarts;
    }

    void ControlFlowCompiler::compileCaseBody(ast::ASTNode* caseNode)
    {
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
    }
}

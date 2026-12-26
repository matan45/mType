#include "ShortCircuitCompiler.hpp"
#include <utility>
#include "ConditionCompiler.hpp"
#include "../types/NullFlowPreview.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"

namespace vm::compiler::visitors
{
    void ShortCircuitCompiler::compile(ast::BinaryOpNode* node)
    {
        for (auto* operation : types::logicalChain(node))
        {
            chain.push_back({operation, {operation->getRight()}});
        }
        first.node = chain.front().node->getLeft();
        first.type = ctx.typeInference.inferExpressionType(first.node);
        first.className = ctx.typeInference.inferOperandClassName(first.node);
        // The right operands are inferred in other states, and then compiled.
        ctx.typeInference.endChain();
        first.facts = types::analyzeNullOperand(first.node);
        inferRightOperands();
        validateOperands();

        first.node->accept(ctx.visitor);
        left = std::move(first.facts);
        for (size_t i = 0; i < chain.size(); ++i)
        {
            compileOperation(i);
            types::combineNullOperands(left, chain[i].node->getOperator(), chain[i].right.facts);
        }
    }

    bool ShortCircuitCompiler::runsWhenTrue(size_t index) const
    {
        return chain[index].node->getOperator() == token::TokenType::AND;
    }

    bool ShortCircuitCompiler::addsToPrevious(size_t index) const
    {
        return index > 0 && runsWhenTrue(index) == runsWhenTrue(index - 1) &&
               chain[index - 1].right.facts.assigned.empty();
    }

    void ShortCircuitCompiler::inferRightOperands()
    {
        types::NullFlowPreview flow(&ctx.nullNarrowing, ctx.typeInference);
        flow.evaluate(first.node);
        left = first.facts;
        flow.assume(left.facts, runsWhenTrue(0));
        for (size_t i = 0; i < chain.size(); ++i)
        {
            if (addsToPrevious(i) && (i > 1 || first.facts.assigned.empty()))
            {
                flow.assume(chain[i - 1].right.facts.facts, runsWhenTrue(i));
            }
            else if (i > 0)
            {
                // The left operand is an operation, of which a part may not run.
                flow.restart(left.assigned);
                flow.assume(left.facts, runsWhenTrue(i));
            }
            Operand& right = chain[i].right;
            right.type = ctx.typeInference.inferExpressionType(right.node);
            right.className = ctx.typeInference.inferExpressionClassName(right.node);
            right.facts = types::analyzeNullOperand(right.node);
            types::combineNullOperands(left, chain[i].node->getOperator(), right.facts);
        }
    }

    // The outermost operation first: of two mistakes the last one is reported.
    void ShortCircuitCompiler::validateOperands()
    {
        const auto typeOf = [](const Operand& operand) {
            return dynamic_cast<ast::NullNode*>(operand.node) ? value::ValueType::NULL_TYPE : operand.type;
        };
        for (size_t i = chain.size(); i-- > 0;)
        {
            const ast::BinaryOpNode& operation = *chain[i].node;
            const Operand& before = i == 0 ? first : Operand{chain[i - 1].node};
            ctx.typeValidator.validateBinaryOperation(typeOf(before), before.className, typeOf(chain[i].right),
                                                      chain[i].right.className, operation.getOperator(),
                                                      operation.getLocation());
        }
    }

    void ShortCircuitCompiler::toBool(const Operand& operand, const ast::BinaryOpNode& operation)
    {
        const std::string symbol = operation.getOperator() == token::TokenType::AND ? "&&" : "||";
        ConditionCompiler::operandToBool(ctx, operand.node, operand.type, operand.className, symbol);
    }

    // The left operand has been compiled.
    void ShortCircuitCompiler::compileOperation(size_t index)
    {
        ast::BinaryOpNode* const node = chain[index].node;
        const Operand& right = chain[index].right;
        const bool whenTrue = runsWhenTrue(index);
        toBool(index == 0 ? first : Operand{chain[index - 1].node}, *node);
        const size_t skipRight = ctx.emitter.emitJump(
            whenTrue ? bytecode::OpCode::JUMP_IF_FALSE_OR_POP : bytecode::OpCode::JUMP_IF_TRUE_OR_POP, node);

        // MYT-749: the result comes from the left operand alone or from both.
        const auto assume = [&](const types::NullConditionFacts& facts, bool holds) {
            holds ? ctx.nullNarrowing.assumeTrue(facts) : ctx.nullNarrowing.assumeFalse(facts);
        };
        const types::NullFlowState afterLeft = ctx.nullNarrowing.state();
        const bool adds = afterRight && addsToPrevious(index);
        if (adds)
        {
            ctx.nullNarrowing.setState(*std::exchange(afterRight, std::nullopt));
        }
        assume(adds ? chain[index - 1].right.facts.facts : left.facts, whenTrue);
        const types::NullFlowState beforeRight = ctx.nullNarrowing.state();
        right.node->accept(ctx.visitor);
        toBool(right, *node);

        types::NullFlowState both = ctx.nullNarrowing.state();
        ctx.nullNarrowing.setState(afterLeft);
        const bool isNothingNew = whenTrue ? left.facts.whenFalseNonNull.empty() && !left.facts.neverFalse
                                           : left.facts.whenTrueNonNull.empty() && !left.facts.neverTrue;
        if (isNothingNew && both == beforeRight)
        {
            afterRight = std::move(both);  // it knows all that is known after the left operand
        }
        else
        {
            afterRight.reset();
            assume(left.facts, !whenTrue);
            ctx.nullNarrowing.join(both);
        }
        ctx.emitter.patchJump(skipRight);
    }
}

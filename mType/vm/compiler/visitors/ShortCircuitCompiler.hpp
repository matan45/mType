#pragma once
#include <optional>
#include <string>
#include <vector>
#include "CompilerContext.hpp"
#include "../types/NullConditionFacts.hpp"
#include "../types/NullFlowState.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::visitors
{
    /**
     * Compiles `&&` and `||`: the right operand runs only when needed (`&&`
     * skips it when the left one is false, `||` when it is true), under the
     * null facts the left one establishes. A Bool operand is unboxed.
     *
     * `a && b && c` is compiled as one chain, from a on: what is known grows by
     * one operand at a time. Each operation used to find it out again from all
     * the operands before, so a condition of 300 parts took seconds.
     */
    class ShortCircuitCompiler
    {
    public:
        explicit ShortCircuitCompiler(CompilerContext& ctx) : ctx(ctx) {}

        void compile(ast::BinaryOpNode* node);

    private:
        struct Operand
        {
            ast::ASTNode* node;
            value::ValueType type = value::ValueType::BOOL;  // an operation of the chain
            std::string className = "";
            types::NullOperandFacts facts = {};
        };
        struct Operation
        {
            ast::BinaryOpNode* node;
            Operand right;
        };

        // Infers and checks all operands before the first one is compiled.
        void inferRightOperands();
        void validateOperands();
        void compileOperation(size_t index);
        void toBool(const Operand& operand, const ast::BinaryOpNode& operation);
        // Whether the right operand of the operation runs when its left one is true.
        [[nodiscard]] bool runsWhenTrue(size_t index) const;
        // Whether the operation runs its right operand in the state of the one
        // before, with only the facts of that one's right operand added.
        [[nodiscard]] bool addsToPrevious(size_t index) const;

        CompilerContext& ctx;
        Operand first{};
        std::vector<Operation> chain;  // the innermost first
        // Of the operand on the left of the operation being looked at.
        types::NullOperandFacts left;
        // The state after the last right operand, when that one changed nothing.
        std::optional<types::NullFlowState> afterRight;
    };
}

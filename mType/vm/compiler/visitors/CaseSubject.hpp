#pragma once
#include <optional>
#include <string>
#include <vector>
#include "CompilerContext.hpp"
#include "TemporaryLocal.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::visitors
{
    /**
     * The value a `switch` or `match` compares with its case labels.
     *
     * `case label` follows the rule of `subject == label`: what `==` refuses is
     * a compile error, a box facing a primitive is unboxed, and an int facing a
     * float is widened. EQ itself is strict, so `switch (new Int(2))` never took
     * `case 2:`. One difference: a null subject is equal to `case null` only,
     * where `==` would fail on it.
     */
    class CaseSubject
    {
    public:
        CaseSubject(CompilerContext& context, ast::SwitchNode* node);
        CaseSubject(CompilerContext& context, ast::MatchNode* node);

        // Throws a TypeException for the first label the subject cannot equal.
        void requireComparable(const std::vector<ast::ASTNode*>& labels) const;

        // Takes the subject's value from the stack and keeps it, also unboxed
        // when one of `labels` is compared with what the box holds.
        void store(const std::vector<ast::ASTNode*>& labels);
        // Pushes the value as it was, for the case `caseNode`.
        void load(ast::ASTNode* caseNode) const;

        // Pushes whether the subject equals `label`, which it evaluates.
        void emitComparison(ast::ASTNode* label, ast::ASTNode* caseNode) const;

    private:
        struct Operand
        {
            value::ValueType type;
            std::string className;
        };

        CompilerContext& ctx;
        ast::ASTNode* statement;
        std::string keyword;
        Operand subject;
        std::optional<TemporaryLocal> raw;
        std::optional<TemporaryLocal> unboxed;

        Operand operandOf(ast::ASTNode* node) const;
        // The type `operand` is compared as with `other`: a box may be unboxed.
        static value::ValueType comparedAs(const Operand& operand, const Operand& other);
        bool canEqual(const Operand& label) const;
        std::string describe(const Operand& label) const;
    };
}

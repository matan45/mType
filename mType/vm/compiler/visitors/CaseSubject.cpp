#include "CaseSubject.hpp"
#include <algorithm>
#include "BoxUnboxing.hpp"
#include "NumericWidening.hpp"
#include "OpenValueCheck.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../types/OperatorErrorText.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/statements/MatchNode.hpp"
#include "../../../ast/nodes/statements/SwitchNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"

namespace vm::compiler::visitors
{
    using ::types::TypeConversionUtils;

    CaseSubject::CaseSubject(CompilerContext& context, ast::SwitchNode* node)
        : ctx(context), statement(node), keyword("switch"), subject(operandOf(node->getExpression()))
    {
    }

    CaseSubject::CaseSubject(CompilerContext& context, ast::MatchNode* node)
        : ctx(context), statement(node), keyword("match"), subject(operandOf(node->getExpression()))
    {
    }

    CaseSubject::Operand CaseSubject::operandOf(ast::ASTNode* node) const
    {
        return {node, ctx.typeInference.inferExpressionType(node),
                TypeConversionUtils::stripNullable(ctx.typeInference.inferExpressionClassName(node))};
    }

    value::ValueType CaseSubject::comparedAs(const Operand& operand, const Operand& other) const
    {
        const auto beside = [this](const Operand& one, const Operand& two) {
            return OpenValueCheck::besideOperand(ctx, one.node, one.type, two.type, two.className,
                                                 token::TokenType::EQUALS);
        };
        return types::BoxOperatorPlan::unboxedOperand(beside(operand, other), operand.className,
                                                      beside(other, operand), other.className,
                                                      token::TokenType::EQUALS);
    }

    void CaseSubject::requireComparable(const std::vector<ast::ASTNode*>& labels) const
    {
        for (ast::ASTNode* label : labels)
        {
            const Operand operand = operandOf(label);
            if (!canEqual(operand))
            {
                throw errors::TypeException(describe(operand), label->getLocation());
            }
        }
    }

    bool CaseSubject::canEqual(const Operand& label) const
    {
        return ctx.typeValidator.isEqualityComparable(subject.type, subject.className, label.type, label.className);
    }

    std::string CaseSubject::describe(const Operand& label) const
    {
        const auto nameOf = [](const Operand& operand) {
            return operand.className.empty() ? TypeConversionUtils::getTypeDisplayName(operand.type)
                                             : operand.className;
        };
        return types::OperatorErrorText::caseCannotMatch(keyword, nameOf(label), nameOf(subject));
    }

    void CaseSubject::store(const std::vector<ast::ASTNode*>& labels)
    {
        raw.emplace(ctx, "$case_subject", statement);
        raw->store();
        const bool needsUnboxed = subject.type != value::ValueType::VOID &&
            std::any_of(labels.begin(), labels.end(), [this](ast::ASTNode* label) {
                return comparedAs(subject, operandOf(label)) != subject.type;
            });
        if (needsUnboxed)
        {
            BoxUnboxing::emitGetValueOrNull(ctx, statement);
            unboxed.emplace(ctx, "$case_unboxed", statement);
            unboxed->store();
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, statement);
    }

    void CaseSubject::load(ast::ASTNode* caseNode) const
    {
        raw->loadAt(caseNode);
    }

    void CaseSubject::emitComparison(ast::ASTNode* label, ast::ASTNode* caseNode) const
    {
        const Operand operand = operandOf(label);
        const value::ValueType subjectType = comparedAs(subject, operand);
        const value::ValueType labelType = comparedAs(operand, subject);
        const bool mixed = NumericWidening::isMixedIntFloat(subjectType, labelType);

        const bool isOpen = subject.type == value::ValueType::VOID;
        (isOpen || subjectType == subject.type ? raw : unboxed)->loadAt(caseNode);
        if (isOpen && subjectType != subject.type)
        {
            OpenValueCheck::emit(ctx, subjectType, true, caseNode);
        }
        if (mixed && subjectType == value::ValueType::INT)
        {
            NumericWidening::emitIntToFloat(ctx, caseNode);
        }
        label->accept(ctx.visitor);
        if (labelType != operand.type && operand.type == value::ValueType::VOID)
        {
            OpenValueCheck::emit(ctx, labelType, true, label);
        }
        else if (labelType != operand.type)
        {
            BoxUnboxing::emitGetValueOrNull(ctx, label);
        }
        if (mixed && labelType == value::ValueType::INT)
        {
            NumericWidening::emitIntToFloat(ctx, label);
        }
        ctx.emitter.emitWithLocation(bytecode::OpCode::EQ, caseNode);
    }
}

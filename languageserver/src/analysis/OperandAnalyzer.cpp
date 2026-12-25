#include "OperandAnalyzer.hpp"

#include "AstPositionIndex.hpp"
#include "OperandNullness.hpp"
#include "OperandTypes.hpp"
#include "ScopeResolver.hpp"
#include "TypeHierarchy.hpp"
#include "../DocumentManager.hpp"

#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../mType/ast/nodes/statements/CaseNode.hpp"
#include "../../../mType/ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchNode.hpp"
#include "../../../mType/ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/nodes/statements/SwitchNode.hpp"
#include "../../../mType/ast/utils/ReflectionDeclarations.hpp"
#include "../../../mType/diagnostics/ExceptionConverter.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/errors/TypeException.hpp"
#include "../../../mType/types/BuiltinPromise.hpp"
#include "../../../mType/vm/compiler/types/OperatorErrorText.hpp"

#include <memory>
#include <string>
#include <utility>

namespace mtype::lsp {

namespace {

namespace nodes = ast::nodes::expressions;
namespace statements = ast::nodes::statements;
using analysis::OperandTypes;
using value::ValueType;
using vm::compiler::types::OperatorErrorText;
using vm::compiler::types::OperatorTable;
using vm::compiler::types::TypeValidator;
using Op = token::TokenType;

std::string unarySymbol(Op op) {
    switch (op) {
    case Op::INCREMENT: return "++";
    case Op::DECREMENT: return "--";
    case Op::NOT: return "!";
    case Op::BITWISE_NOT: return "~";
    default: return TypeValidator::binaryOperatorText(op);
    }
}

class OperandWalker {
public:
    explicit OperandWalker(const Document& doc)
        : doc_(doc), hierarchy_(*doc.environment), scopes_(doc.environment) {
        for (const auto& root : doc.ast) {
            auto* program = dynamic_cast<const statements::ProgramNode*>(root.get());
            if (program) importedNames_.merge(ast::utils::importedNames(*program));
        }
    }

    std::vector<diagnostics::Diagnostic> run() {
        for (const auto& root : doc_.ast) visit(root.get());
        return std::move(out_);
    }

private:
    const Document& doc_;
    const analysis::TypeHierarchy hierarchy_;
    OperandTypes::Names importedNames_;
    std::vector<const ast::ASTNode*> path_;  // root -> the node being visited
    analysis::ScopeResolver scopes_;
    std::unique_ptr<OperandTypes> types_;  // of the class and callable below
    const ast::ASTNode* class_ = nullptr;
    const ast::ASTNode* callable_ = nullptr;
    std::vector<diagnostics::Diagnostic> out_;

    void visit(const ast::ASTNode* node) {
        if (!node) return;
        path_.push_back(node);
        // The operands first: what is made of a wrong one is not judged.
        if (const auto* operation = compoundOperation(node)) {
            visit(operation);
        } else {
            forEachChild(node, [this](const ast::ASTNode* child) {
                visit(child);
                return false;
            });
        }
        if (auto* binary = dynamic_cast<const nodes::BinaryExpNode*>(node)) {
            auto& types = typesHere();
            check(types, node, [&] { checkBinary(types, *binary); });
        } else if (auto* unary = dynamic_cast<const nodes::UnaryExpNode*>(node)) {
            auto& types = typesHere();
            check(types, node, [&] { checkUnary(types, *unary); });
        } else {
            checkCases(node);
        }
        path_.pop_back();
    }

    // The types at the node being visited.
    OperandTypes& typesHere() {
        const auto& scope = scopes_.at(path_);
        if (!types_ || class_ != scope.enclosingClass || callable_ != scope.enclosingCallable) {
            types_ = std::make_unique<OperandTypes>(doc_, hierarchy_, importedNames_, scope);
            class_ = scope.enclosingClass;
            callable_ = scope.enclosingCallable;
        }
        return *types_;
    }

    template <typename Check>
    void check(OperandTypes& types, const ast::ASTNode* node, const Check& judge) {
        try {
            judge();
        } catch (const errors::TypeException& error) {
            types.forget(node);
            out_.push_back(diagnostics::fromException(error));
        }
    }

    // Of `a.f += 1` the operation `a.f + 1`, null for any other node.
    // forEachChild leaves it out, since the source has `a.f` once.
    static const ast::ASTNode* compoundOperation(const ast::ASTNode* node) {
        if (auto* store = dynamic_cast<const statements::MemberAssignmentNode*>(node)) {
            return store->getCompoundRead() ? store->getValue() : nullptr;
        }
        auto* store = dynamic_cast<const statements::IndexAssignmentNode*>(node);
        return store && store->getCompoundRead() ? store->getValue() : nullptr;
    }

    void checkBinary(OperandTypes& types, const nodes::BinaryExpNode& operation) const {
        const Op op = operation.getOperator();
        const auto left = types.of(operation.getLeft());
        const auto right = types.of(operation.getRight());
        types.validator().validateBinaryOperation(left.type, left.className, right.type, right.className, op,
                                                  operation.getLocation());
        if (OperatorTable::isEquality(op)) return;
        const std::string symbol = TypeValidator::binaryOperatorText(op);
        if (op == Op::AND || op == Op::OR) {
            requireBool(left, operation.getLeft(), symbol);
            requireBool(right, operation.getRight(), symbol);
        }
        // Beside a string a null is the text "null", unless `+` calls String.add.
        const bool joinsText = (left.type == ValueType::STRING || right.type == ValueType::STRING) &&
                               types.of(&operation).type == ValueType::STRING;
        if (joinsText) return;
        requireNonNull(types, operation.getLeft(), symbol);
        requireNonNull(types, operation.getRight(), symbol);
    }

    void checkUnary(OperandTypes& types, const nodes::UnaryExpNode& operation) const {
        const ast::ASTNode* operand = operation.getOperand();
        const std::string symbol = unarySymbol(operation.getOperator());
        const auto type = types.of(operand);
        if (operation.getOperator() == Op::NOT) {
            requireBool(type, operand, symbol);
        } else if (!OperatorTable::takes(operation.getOperator(),
                                         types.validator().operandKinds().of(type.type, type.className))) {
            throw errors::TypeException(
                OperatorErrorText::notANumber(symbol, TypeValidator::operandText(type.type, type.className)),
                operand->getLocation());
        }
        requireNonNull(types, operand, symbol);
    }

    void requireBool(const OperandTypes::Operand& type, const ast::ASTNode* operand, const std::string& symbol) const {
        const bool isObject = type.type == ValueType::OBJECT;
        const bool isBool = type.type == ValueType::BOOL || (isObject && type.className == "Bool");
        if (isBool || type.type == ValueType::VOID) return;
        const bool isPromise = isObject && types::BuiltinPromise::isNamedBy(type.className, doc_.environment.get());
        throw errors::TypeException(
            OperatorErrorText::notABool(OperatorErrorText::logicalOperand(symbol),
                                        TypeValidator::operandText(type.type, type.className), isObject, isPromise),
            operand->getLocation());
    }

    void requireNonNull(const OperandTypes& types, const ast::ASTNode* operand, const std::string& symbol) const {
        if (!types.isDeclaredNullable(operand) || analysis::OperandNullness::mayBeChecked(path_, operand)) return;
        throw errors::TypeException(OperatorErrorText::mayBeNull(symbol), operand->getLocation());
    }

    void checkCases(const ast::ASTNode* node) {
        if (auto* choice = dynamic_cast<const statements::SwitchNode*>(node)) {
            auto& types = typesHere();
            for (const auto& child : choice->getCases()) {
                auto* label = dynamic_cast<const statements::CaseNode*>(child.get());
                if (label) checkLabel(types, choice->getExpression(), label->getValue(), "switch");
            }
        } else if (auto* match = dynamic_cast<const statements::MatchNode*>(node)) {
            auto& types = typesHere();
            for (const auto& child : match->getCases()) {
                auto* label = dynamic_cast<const statements::MatchCaseNode*>(child.get());
                if (label) checkLabel(types, match->getExpression(), label->getValueExpression(), "match");
            }
        }
    }

    void checkLabel(OperandTypes& types, const ast::ASTNode* subjectNode, const ast::ASTNode* label,
                    const std::string& keyword) {
        if (!subjectNode || !label) return;
        check(types, label, [&] {
            const auto subject = types.of(subjectNode);
            const auto type = types.of(label);
            if (types.validator().isEqualityComparable(subject.type, subject.className, type.type, type.className)) {
                return;
            }
            throw errors::TypeException(
                OperatorErrorText::caseCannotMatch(keyword, TypeValidator::operandText(type.type, type.className),
                                                   TypeValidator::operandText(subject.type, subject.className)),
                label->getLocation());
        });
    }
};

} // namespace

std::vector<diagnostics::Diagnostic> OperandAnalyzer::analyze(const Document& doc) {
    try {
        if (!doc.environment) return {};
        return OperandWalker(doc).run();
    } catch (...) {
        return {}; // an analysis bug must never break parsing
    }
}

} // namespace mtype::lsp

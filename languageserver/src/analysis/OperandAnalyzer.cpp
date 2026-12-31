#include "OperandAnalyzer.hpp"

#include "OperandNullness.hpp"
#include "TypedWalk.hpp"
#include "../DocumentManager.hpp"

#include "../../../mType/ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../mType/ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../mType/ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../mType/ast/nodes/statements/CaseNode.hpp"
#include "../../../mType/ast/nodes/statements/DoWhileNode.hpp"
#include "../../../mType/ast/nodes/statements/ForNode.hpp"
#include "../../../mType/ast/nodes/statements/IfNode.hpp"
#include "../../../mType/ast/nodes/statements/IndexAssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchNode.hpp"
#include "../../../mType/ast/nodes/statements/SwitchNode.hpp"
#include "../../../mType/ast/nodes/statements/WhileNode.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/types/BuiltinPromise.hpp"
#include "../../../mType/vm/compiler/types/ElementAccess.hpp"
#include "../../../mType/vm/compiler/types/OperatorErrorText.hpp"

#include <string>

namespace mtype::lsp {

namespace {

namespace nodes = ast::nodes::expressions;
namespace statements = ast::nodes::statements;
using analysis::OperandTypes;
using value::ValueType;
using vm::compiler::types::ElementAccess;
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

// What decides which way `statement` goes, by the compiler's name for it.
struct Condition {
    const ast::ASTNode* expression = nullptr;
    const char* statement = "";
};

Condition conditionOf(const ast::ASTNode* node) {
    if (auto* choice = dynamic_cast<const statements::IfNode*>(node)) return {choice->getCondition(), "if"};
    if (auto* loop = dynamic_cast<const statements::WhileNode*>(node)) return {loop->getCondition(), "while"};
    if (auto* loop = dynamic_cast<const statements::ForNode*>(node)) return {loop->getCondition(), "for"};
    if (auto* loop = dynamic_cast<const statements::DoWhileNode*>(node)) return {loop->getCondition(), "do ... while"};
    auto* choice = dynamic_cast<const nodes::TernaryExpNode*>(node);
    return choice ? Condition{choice->getCondition(), "?:"} : Condition{};
}

class OperandWalk final : public analysis::TypedWalk {
public:
    explicit OperandWalk(const Document& doc) : TypedWalk(doc) {}

private:
    void judge(const ast::ASTNode* node) override {
        if (auto* binary = dynamic_cast<const nodes::BinaryExpNode*>(node)) {
            check(node, [&] { checkBinary(typesHere(), *binary); });
        } else if (auto* unary = dynamic_cast<const nodes::UnaryExpNode*>(node)) {
            check(node, [&] { checkUnary(typesHere(), *unary); });
        } else if (auto* wait = dynamic_cast<const nodes::AwaitExpression*>(node)) {
            check(node, [&] { checkAwaited(typesHere(), wait->getExpressionPtr()); });
        } else if (auto* element = dynamic_cast<const nodes::IndexAccessNode*>(node)) {
            check(node, [&] { checkElement(typesHere(), element->getCollection()); });
        } else if (auto* store = dynamic_cast<const statements::IndexAssignmentNode*>(node)) {
            // `a[i] += 1` reads `a[i]` too, which was judged as such.
            if (!store->getCompoundRead()) check(node, [&] { checkElement(typesHere(), store->getObject()); });
        } else {
            checkCases(node);
        }
        // Here, where the variable of a `for` is in scope.
        const auto condition = path().size() > 1 ? conditionOf(path()[path().size() - 2]) : Condition{};
        if (condition.expression == node) {
            check(node, [&] { checkCondition(typesHere(), node, condition.statement); });
        }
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
            const std::string place = OperatorErrorText::logicalOperand(symbol);
            requireBool(left, operation.getLeft(), place);
            requireBool(right, operation.getRight(), place);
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
            requireBool(type, operand, OperatorErrorText::logicalOperand(symbol));
        } else if (!OperatorTable::takes(operation.getOperator(),
                                         types.validator().operandKinds().of(type.type, type.className))) {
            throw errors::TypeException(
                OperatorErrorText::notANumber(symbol, TypeValidator::operandText(type.type, type.className)),
                operand->getLocation());
        }
        requireNonNull(types, operand, symbol);
    }

    // An `Object` and a type parameter may stand for a promise. An async
    // function gives one also in a program that declares a class Promise.
    void checkAwaited(OperandTypes& types, const ast::ASTNode* awaited) const {
        const auto type = types.of(awaited);
        const bool mayBePromise = type.type == ValueType::VOID || type.type == ValueType::NULL_TYPE ||
                                  types::BuiltinPromise::isInstanceOf(type.className, nullptr) ||
                                  types.isOfTypeParameter(awaited);
        if (mayBePromise) return;
        throw errors::TypeException(
            OperatorErrorText::notAPromise(TypeValidator::operandText(type.type, type.className)),
            awaited->getLocation());
    }

    void checkCondition(OperandTypes& types, const ast::ASTNode* condition, const std::string& statement) const {
        const std::string place = OperatorErrorText::conditionOf(statement);
        requireBool(types.of(condition), condition, place);
        if (mayBeNull(types, condition)) {
            throw errors::TypeException(OperatorErrorText::conditionMayBeNull(place), condition->getLocation());
        }
    }

    // `array` in `array[i]`.
    void checkElement(OperandTypes& types, const ast::ASTNode* array) const {
        const auto type = types.of(array);
        if (type.type == ValueType::VOID || type.type == ValueType::NULL_TYPE || type.type == ValueType::ARRAY) return;
        const auto& environment = *document().environment;
        // An `Object` and a type parameter may stand for an array.
        const bool mayBeArray = type.type == ValueType::OBJECT &&
                                (ElementAccess::shapeOf(environment, type.className) !=
                                     ElementAccess::ArrayShape::NotArray ||
                                 types.isOfTypeParameter(array));
        if (mayBeArray) return;
        throw errors::TypeException(
            ElementAccess::errorText(environment, TypeValidator::operandText(type.type, type.className)),
            array->getLocation());
    }

    // `place` names what must be a bool, as OperatorErrorText does.
    void requireBool(const OperandTypes::Operand& type, const ast::ASTNode* operand, const std::string& place) const {
        const bool isObject = type.type == ValueType::OBJECT;
        const bool isBool = type.type == ValueType::BOOL || (isObject && type.className == "Bool");
        if (isBool || type.type == ValueType::VOID) return;
        const bool isPromise = isObject && types::BuiltinPromise::isNamedBy(type.className, document().environment.get());
        throw errors::TypeException(
            OperatorErrorText::notABool(place, TypeValidator::operandText(type.type, type.className), isObject,
                                        isPromise),
            operand->getLocation());
    }

    bool mayBeNull(const OperandTypes& types, const ast::ASTNode* operand) const {
        return types.isDeclaredNullable(operand) && !analysis::OperandNullness::mayBeChecked(path(), operand);
    }

    void requireNonNull(const OperandTypes& types, const ast::ASTNode* operand, const std::string& symbol) const {
        if (mayBeNull(types, operand)) {
            throw errors::TypeException(OperatorErrorText::mayBeNull(symbol), operand->getLocation());
        }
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
        check(label, [&] {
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
        return OperandWalk(doc).run();
    } catch (...) {
        return {}; // an analysis bug must never break parsing
    }
}

} // namespace mtype::lsp

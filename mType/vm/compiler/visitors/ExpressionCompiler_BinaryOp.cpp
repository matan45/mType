#include "ExpressionCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "ConditionCompiler.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/FloatNode.hpp"
#include "../../../ast/nodes/expressions/BoolNode.hpp"
#include "../../../ast/nodes/expressions/StringNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../types/NullConditionFacts.hpp"
#include "ElementRead.hpp"
#include "NullableValueCheck.hpp"
#include "NumericWidening.hpp"
#include "../types/BoxOperatorPlan.hpp"

namespace vm::compiler::visitors
{
    using types::TypeInferenceEngine;

    namespace
    {
        // MYT-606: a mixed int/float operation had its int operand widened, so
        // it is a float one.
        emission::ArithmeticSpecialization specializationOf(token::TokenType op, value::ValueType left,
                                                            value::ValueType right)
        {
            if (left == value::ValueType::INT && right == value::ValueType::INT)
            {
                return emission::ArithmeticSpecialization::INT;
            }
            const bool isFloat = (left == value::ValueType::FLOAT && right == value::ValueType::FLOAT) ||
                                 (NumericWidening::widensMixedOperands(op) &&
                                  NumericWidening::isMixedIntFloat(left, right));
            return isFloat ? emission::ArithmeticSpecialization::FLOAT : emission::ArithmeticSpecialization::NONE;
        }

        value::ValueType typeOrNull(ast::ASTNode* operand, value::ValueType type)
        {
            return dynamic_cast<ast::NullNode*>(operand) ? value::ValueType::NULL_TYPE : type;
        }
    }

    void ExpressionCompiler::compileLeftOperand(ast::ASTNode* left)
    {
        if (!dynamic_cast<ast::BinaryOpNode*>(left))
        {
            TypeInferenceEngine::BinaryChainScope(ctx.typeInference).end();
        }
        left->accept(ctx.visitor);
    }

    value::Value ExpressionCompiler::compileBinaryOp(ast::BinaryOpNode* node)
    {
        TypeInferenceEngine::BinaryChainScope chain(ctx.typeInference);

        // Try STRING_BUILD optimization for interpolation chains (3+ segments)
        if (tryEmitStringBuild(node))
        {
            return std::monostate{};
        }

        auto op = node->getOperator();

        auto leftType = ctx.typeInference.inferExpressionType(node->getLeft());
        auto leftClassName = ctx.typeInference.inferOperandClassName(node->getLeft());

        // Handle short-circuit logical operators before normal right-side
        // inference so null guards on the left narrow nullable receivers on
        // the right operand.
        if (op == token::TokenType::AND || op == token::TokenType::OR)
        {
            return compileShortCircuit(node, leftType, leftClassName);
        }

        auto rightType = ctx.typeInference.inferExpressionType(node->getRight());
        auto rightClassName = ctx.typeInference.inferOperandClassName(node->getRight());

        // Operator overloading FIRST for Box types (Int/Float/Bool/String):
        // transforms operators into method calls (e.g. a + b → a.add(b)).
        // Must check BEFORE validation since Box types don't support primitive operators.
        if (tryEmitOperatorOverloading(node, node->getLeft(), node->getRight(), op))
        {
            return std::monostate{};
        }

        return compilePrimitiveBinaryOp(node, leftType, leftClassName, rightType, rightClassName);
    }

    // A binary operator that is not a box call: validated and emitted on the
    // operands' compiled types, with a typed opcode when they allow one.
    value::Value ExpressionCompiler::compilePrimitiveBinaryOp(ast::BinaryOpNode* node,
                                                              value::ValueType leftType,
                                                              const std::string& leftClassName,
                                                              value::ValueType rightType,
                                                              const std::string& rightClassName)
    {
        const auto op = node->getOperator();
        // MYT-609: an operand unboxed from a box counts as the primitive it
        // becomes, in a comparison and (MYT-612) in arithmetic facing a number,
        // so `intVar + boxedInt` is an int add (types::BoxOperatorPlan, which
        // type inference shares).
        const value::ValueType leftOperand =
            types::BoxOperatorPlan::unboxedOperand(leftType, leftClassName, rightType, rightClassName, op);
        const value::ValueType rightOperand =
            types::BoxOperatorPlan::unboxedOperand(rightType, rightClassName, leftType, leftClassName, op);

        ctx.typeValidator.validateBinaryOperation(
            typeOrNull(node->getLeft(), leftType), leftClassName,
            typeOrNull(node->getRight(), rightType), rightClassName, op, node->getLocation());

        const bool takesNull = types::OperatorTable::isEquality(op) ||
            (op == token::TokenType::PLUS &&
             (leftType == value::ValueType::STRING || rightType == value::ValueType::STRING));
        ElementRead::setTakesNull(node->getLeft(), takesNull);
        ElementRead::setTakesNull(node->getRight(), takesNull);

        compileLeftOperand(node->getLeft());
        convertBinaryOperand(node->getLeft(), leftType, leftOperand, rightOperand, op);
        node->getRight()->accept(ctx.visitor);
        convertBinaryOperand(node->getRight(), rightType, rightOperand, leftOperand, op);

        // A null box stays null in `==` and `!=`: no typed opcode there.
        const bool mayBeNull = types::OperatorTable::isEquality(op) &&
                               (leftOperand != leftType || rightOperand != rightType);
        const auto spec = mayBeNull ? emission::ArithmeticSpecialization::NONE
                                    : specializationOf(op, leftOperand, rightOperand);
        ctx.emitter.emitWithLocation(ctx.emitter.getBinaryOpCode(op, spec), node);

        return std::monostate{};
    }

    // `&&` and `||`: the right operand runs only when needed (`&&` skips it
    // when the left one is false, `||` when it is true), under the null facts
    // the left one establishes. A Bool operand is unboxed.
    value::Value ExpressionCompiler::compileShortCircuit(ast::BinaryOpNode* node, value::ValueType leftType,
                                                         const std::string& leftClassName)
    {
        auto op = node->getOperator();
        auto leftFacts = types::analyzeNullCondition(node->getLeft());
        const auto& rightNarrowingFacts =
            op == token::TokenType::AND
                ? leftFacts.whenTrueNonNull
                : leftFacts.whenFalseNonNull;

        value::ValueType rightType;
        std::string rightClassName;
        {
            types::ScopedNullNarrowing narrowing(ctx.nullNarrowing,
                                                 rightNarrowingFacts);
            TypeInferenceEngine::SeparateInferenceScope separate(ctx.typeInference);
            rightType = ctx.typeInference.inferExpressionType(node->getRight());
            rightClassName =
                ctx.typeInference.inferExpressionClassName(node->getRight());
        }

        ctx.typeValidator.validateBinaryOperation(typeOrNull(node->getLeft(), leftType), leftClassName,
                                                  typeOrNull(node->getRight(), rightType), rightClassName,
                                                  op, node->getLocation());

        const std::string symbol = op == token::TokenType::AND ? "&&" : "||";
        compileLeftOperand(node->getLeft());
        ConditionCompiler::operandToBool(ctx, node->getLeft(), leftType, leftClassName, symbol);

        const auto skipRight = op == token::TokenType::AND
            ? bytecode::OpCode::JUMP_IF_FALSE_OR_POP : bytecode::OpCode::JUMP_IF_TRUE_OR_POP;
        size_t jumpOffset = ctx.emitter.emitJump(skipRight, node);
        // MYT-749: the result comes from the left operand alone or from both.
        const types::NullFlowState afterLeft = ctx.nullNarrowing.state();
        op == token::TokenType::AND ? ctx.nullNarrowing.assumeTrue(leftFacts) : ctx.nullNarrowing.assumeFalse(leftFacts);
        node->getRight()->accept(ctx.visitor);
        ConditionCompiler::operandToBool(ctx, node->getRight(), rightType, rightClassName, symbol);
        const types::NullFlowState afterRight = ctx.nullNarrowing.state();
        ctx.nullNarrowing.setState(afterLeft);
        op == token::TokenType::AND ? ctx.nullNarrowing.assumeFalse(leftFacts) : ctx.nullNarrowing.assumeTrue(leftFacts);
        ctx.nullNarrowing.join(afterRight);

        ctx.emitter.patchJump(jumpOffset);
        return std::monostate{};
    }

    bool ExpressionCompiler::tryEmitOperatorOverloading(ast::BinaryOpNode* node,
                                                        ast::ASTNode* left,
                                                        ast::ASTNode* right,
                                                        token::TokenType op)
    {
        // MYT-612: whether this is a box call is types::BoxOperatorPlan's
        // decision, which type inference shares.
        const auto plan = types::BoxOperatorPlan::of(ctx.typeInference, left, right, op);
        if (!plan)
        {
            return false;
        }

        // a + b -> a.add(b): the receiver, then the argument, each boxed when
        // it is a primitive literal.
        compileLeftOperand(left);
        NullableValueCheck::requireNonNullOperand(ctx, left, op);
        if (plan->boxLeft)
        {
            emitBoxLiteral(plan->boxClass, left);
        }
        right->accept(ctx.visitor);
        NullableValueCheck::requireNonNullOperand(ctx, right, op);
        if (plan->boxRight)
        {
            emitBoxLiteral(plan->boxClass, right);
        }

        size_t methodNameIndex = ctx.program.getConstantPool().addString(plan->callName());
        ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD,
                                     static_cast<uint64_t>(methodNameIndex),
                                     1u,
                                     node);
        return true;
    }

    // Boxes the primitive literal just compiled into `boxClass`.
    void ExpressionCompiler::emitBoxLiteral(const std::string& boxClass, ast::ASTNode* literal)
    {
        size_t classNameIndex = ctx.program.getConstantPool().addString(boxClass);
        auto boxClassDef = ctx.env->findClass(boxClass);
        if (boxClassDef && boxClassDef->isValueClass())
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_VALUE_OBJECT,
                                         static_cast<uint64_t>(classNameIndex),
                                         1u, literal);
            ctx.emitter.emitWithLocation(bytecode::OpCode::OBJECT_TO_VALUE, literal);
        }
        else
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_OBJECT,
                                         static_cast<uint64_t>(classNameIndex),
                                         1u, literal);
        }
    }

    void ExpressionCompiler::flattenStringConcat(ast::ASTNode* node,
                                                  std::vector<ast::ASTNode*>& segments)
    {
        auto* binNode = dynamic_cast<ast::BinaryOpNode*>(node);
        if (binNode && binNode->getOperator() == token::TokenType::PLUS)
        {
            // Check if either side is a string → this is a string concat chain
            auto leftType = ctx.typeInference.inferExpressionType(binNode->getLeft());
            auto rightType = ctx.typeInference.inferExpressionType(binNode->getRight());
            bool isStringConcat = (leftType == value::ValueType::STRING ||
                                   rightType == value::ValueType::STRING);

            if (isStringConcat)
            {
                flattenStringConcat(binNode->getLeft(), segments);
                flattenStringConcat(binNode->getRight(), segments);
                return;
            }
        }
        segments.push_back(node);
    }

    bool ExpressionCompiler::tryEmitStringBuild(ast::BinaryOpNode* node)
    {
        if (node->getOperator() != token::TokenType::PLUS)
        {
            return false;
        }

        // Check if this is a string concatenation
        auto leftType = ctx.typeInference.inferExpressionType(node->getLeft());
        auto rightType = ctx.typeInference.inferExpressionType(node->getRight());
        if (leftType != value::ValueType::STRING && rightType != value::ValueType::STRING)
        {
            return false;
        }

        // Flatten the concatenation chain
        std::vector<ast::ASTNode*> operands;
        flattenStringConcat(node, operands);
        auto segments = joinLiterals(operands);

        // Two operands are just one ADD
        if (operands.size() < 3 && segments.size() == operands.size())
        {
            return false;
        }
        // An empty text only makes the chain a text. An interpolated string
        // that starts with a hole has one (`$"{a}{b}"`).
        if (segments.size() > 1 && segments.front().text && segments.front().text->empty())
        {
            segments.erase(segments.begin());
        }
        emitConcatenation(segments, node);
        return true;
    }

    void ExpressionCompiler::emitConcatenation(const std::vector<ConcatSegment>& segments, ast::ASTNode* node)
    {
        const auto isText = [&](const ConcatSegment& segment) {
            return segment.text || ctx.typeInference.inferExpressionType(segment.node) == value::ValueType::STRING;
        };
        const bool isOneAdd = segments.size() == 2 && (isText(segments[0]) || isText(segments[1]));

        // Compile each segment and push onto stack. None is an operation the
        // kept inferences are for, so they end here.
        TypeInferenceEngine::BinaryChainScope(ctx.typeInference).end();
        for (const auto& segment : segments)
        {
            compileSegment(segment);
        }
        if (segments.size() == 1 && segments[0].text) return;
        if (isOneAdd)
        {
            ctx.emitter.emitWithLocation(bytecode::OpCode::ADD, node);
            return;
        }

        // Emit STRING_BUILD with segment count
        ctx.emitter.emitWithLocation(bytecode::OpCode::STRING_BUILD,
                                     static_cast<uint64_t>(segments.size()), node);
    }

    void ExpressionCompiler::compileSegment(const ConcatSegment& segment)
    {
        if (!segment.text)
        {
            ElementRead::setTakesNull(segment.node, true);  // null is the text "null"
            segment.node->accept(ctx.visitor);
            return;
        }
        const size_t index = ctx.program.getConstantPool().addString(*segment.text);
        ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_STRING, static_cast<uint64_t>(index), segment.node);
    }
}

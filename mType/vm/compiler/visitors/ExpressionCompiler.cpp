#include "ExpressionCompiler.hpp"
#include "VoidValueCheck.hpp"
#include "ConditionCompiler.hpp"
#include "ElementRead.hpp"
#include "FieldAccessEmitter.hpp"
#include "FieldExistenceCheck.hpp"
#include "BoxUnboxing.hpp"
#include "IncrementCompiler.hpp"
#include "NumericOperand.hpp"
#include "NumericWidening.hpp"
#include "../types/DiamondSpelling.hpp"
#include "../types/NullConditionFacts.hpp"
#include "../overload/StaticMemberOwner.hpp"
#include "../types/DeclaredParent.hpp"
#include <cstddef>
#include <cstdint>
#include "LiteralCompiler.hpp"
#include "ArrayCompiler.hpp"
#include "ExpectedTypeScope.hpp"
#include "GenericScopeHelper.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/NullNode.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../errors/UndefinedException.hpp"
#include "../../../diagnostics/IdentifierEnumerator.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        // The type of a branch, for a message.
        std::string typeNameOf(const CompilerContext& ctx, ast::ASTNode* branch)
        {
            if (dynamic_cast<ast::NullNode*>(branch))
            {
                return "null";
            }
            const std::string className = ctx.typeInference.inferExpressionClassName(branch);
            return className.empty()
                ? ::types::TypeConversionUtils::getTypeDisplayName(ctx.typeInference.inferExpressionType(branch))
                : className + (ctx.typeInference.inferExpressionNullable(branch) ? "?" : "");
        }

        bool isDiamond(ast::ASTNode* branch)
        {
            const auto* created = dynamic_cast<ast::nodes::classes::NewNode*>(branch);
            return created && types::DiamondSpelling::isDiamond(created->getClassName());
        }
    }

    ExpressionCompiler::ExpressionCompiler(CompilerContext& context,
                                          LiteralCompiler& literalComp,
                                          ArrayCompiler& arrayComp)
        : ctx(context)
        , literalCompiler(literalComp)
        , arrayCompiler(arrayComp)
    {
    }

    value::Value ExpressionCompiler::compileUnaryOp(ast::UnaryOpNode* node)
    {
        auto op = node->getOperator();

        // MYT-633: ++ and -- store to their operand (IncrementCompiler).
        if (IncrementCompiler::isIncrementOrDecrement(node)) {
            IncrementCompiler(ctx).compile(node);
            return std::monostate{};
        }

        if (op == token::TokenType::NOT)
        {
            auto* operand = node->getOperand();
            operand->accept(ctx.visitor);
            const value::ValueType type = ctx.typeInference.inferExpressionType(operand);
            ConditionCompiler::operandToBool(
                ctx, operand, type,
                type == value::ValueType::OBJECT ? ctx.typeInference.inferExpressionClassName(operand) : "", "!");
        }
        else
        {
            node->getOperand()->accept(ctx.visitor);
            const std::string symbol = op == token::TokenType::MINUS ? "-" : op == token::TokenType::PLUS ? "+" : "~";
            if (!NumericOperand::boxClass(ctx, node->getOperand(), symbol).empty())
            {
                BoxUnboxing::emitGetValue(ctx, node->getOperand());
            }
            else if (op == token::TokenType::BITWISE_NOT)
            {
                BoxUnboxing::unboxTo(ctx, value::ValueType::INT, node->getOperand());
            }
            // `+x` is x, checked and unboxed.
            if (op == token::TokenType::PLUS)
            {
                return std::monostate{};
            }
        }

        bytecode::OpCode opcode = ctx.emitter.getUnaryOpCode(op);
        ctx.emitter.emitWithLocation(opcode, node);

        return std::monostate{};
    }

    // MYT-752: `K<Animal> k = c ? new K<>(dog) : new K<>(cat);`: what the
    // conditional is expected to be, when each branch is that there.
    types::ConditionalType::Result ExpressionCompiler::conditionalResult(ast::TernaryOpNode* node) const
    {
        types::ConditionalType::Result result = ctx.typeInference.conditionalType(node);
        const auto expected = ctx.getCurrentExpectedTypeContext();
        const std::string type = expected.isActive && !expected.isAwaited && !result.type.empty()
            ? ctx.typeInference.classNameFor(node, expected.expectedClassName) : "";
        if (!type.empty())
        {
            result.type = type;
        }
        return result;
    }

    value::Value ExpressionCompiler::compileTernaryOp(ast::TernaryOpNode* node)
    {
        ctx.resolvedTypes.erase(node);
        const types::ConditionalType::Result result = conditionalResult(node);
        // `Object o = c ? id(1) : id("a");`: each branch gives an object there.
        const auto expected = ctx.getCurrentExpectedTypeContext();
        const bool isObject = expected.isActive && expected.expectedClassName == "Object" &&
            (ctx.typeInference.givesBoxFor(node->getTrueExpression(), "Object") ||
             ctx.typeInference.givesBoxFor(node->getFalseExpression(), "Object"));
        if (result.kind == types::ConditionalType::Kind::None && !isObject)
        {
            throw errors::TypeException("The branches of a conditional expression have no common type: " +
                                            typeNameOf(ctx, node->getTrueExpression()) + " and " +
                                            typeNameOf(ctx, node->getFalseExpression()),
                                        node->getLocation());
        }

        // `c ? new K<>(dog) : animals` makes a K<Animal>, as its type says.
        const bool isTarget = (!expected.isActive || expected.expectedClassName == "Object") &&
            (isDiamond(node->getTrueExpression()) || isDiamond(node->getFalseExpression())) &&
            ctx.typeInference.diamondsMayBe(node, result.type);
        const ExpectedTypeScope branches(ctx, isTarget ? ExpectedTypeScope::forOwnTarget(ctx, node, result.type)
                                                       : types::ExpectedTypeContext::none());

        // MYT-608: a null check in the condition narrows each branch, as `if` does.
        const types::NullConditionFacts facts = types::analyzeNullCondition(node->getCondition());
        {
            // What the branches are expected to be is not what the condition is.
            const ExpectedTypeScope scope(ctx, types::ExpectedTypeContext::unknown());
            ConditionCompiler::compile(ctx, node->getCondition(), "?:");
        }
        const bool isStatement = ctx.currentStatement == node;
        const types::NullFlowState afterCondition = ctx.nullNarrowing.state();
        const size_t falseJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_FALSE);
        ctx.nullNarrowing.assumeTrue(facts);
        compileBranch(node->getTrueExpression(), result.type, isStatement);
        const types::NullFlowState afterTrue = ctx.nullNarrowing.state();
        const size_t endJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP);
        ctx.emitter.patchJump(falseJump);
        ctx.nullNarrowing.setState(afterCondition);
        ctx.nullNarrowing.assumeFalse(facts);
        compileBranch(node->getFalseExpression(), result.type, isStatement);
        ctx.nullNarrowing.join(afterTrue);
        ctx.emitter.patchJump(endJump);
        ctx.resolvedTypes[node] = result.type;
        return std::monostate{};
    }

    // MYT-609, MYT-744: both branches leave a value of the conditional's type:
    // `c ? 1 : 2.5` a float, `c ? 1 : box` an int, `c ? 1 : null` an Int.
    void ExpressionCompiler::compileBranch(ast::ASTNode* branch, const std::string& type, bool isStatement)
    {
        if (isStatement)
        {
            // `(c) ? f() : g();` calls a void function and reads nothing.
            const VoidValueCheck::StatementCall statement(ctx, branch);
            branch->accept(ctx.visitor);
        }
        else
        {
            ctx.typeInference.keepNullness(branch);
            branch->accept(ctx.visitor);
        }
        if (type.empty() || BoxUnboxing::boxTo(ctx, type, branch))
        {
            return;
        }
        const bool isBox = types::ConditionalType::isPrimitive(type) &&
            ctx.typeInference.inferExpressionType(branch) == value::ValueType::OBJECT;
        if (!isBox)
        {
            NumericWidening::widenTo(ctx, type, branch);
            return;
        }
        BoxUnboxing::emitGetValue(ctx, branch);
        if (type == "float" && ctx.typeInference.inferExpressionClassName(branch) == "Int")
        {
            NumericWidening::emitIntToFloat(ctx, branch);
        }
    }

    value::Value ExpressionCompiler::compileVariable(ast::VariableNode* node)
    {
        std::string name = node->getName();

        // Check if this is a qualified static access. MYT-608: `Sub::COUNT`
        // reads the field where it is declared (`Base::COUNT`).
        if (name.find("::") != std::string::npos) {
            FieldExistenceCheck(ctx).staticField(name, node->getLocation());
            size_t nameIndex = ctx.program.getConstantPool().addString(
                overload::StaticMemberOwner::qualifiedStaticField(*ctx.env, name));
            ctx.emitter.emitWithLocation(bytecode::OpCode::GET_STATIC, static_cast<uint64_t>(nameIndex), node);
            return std::monostate{};
        }

        // Check if this is a local variable
        size_t localSlot = SIZE_MAX;
        if (ctx.functionFrameManager.isInFunction()) {
            size_t startSlot = ctx.functionFrameManager.currentFrame().localStartSlot;
            localSlot = ctx.variableTracker.resolveLocal(name, startSlot);
        } else {
            // Also check for locals at top level (e.g., catch variables in main script)
            localSlot = ctx.variableTracker.resolveLocal(name, 0);
        }

        if (localSlot != SIZE_MAX) {
            ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(localSlot), node);
            return std::monostate{};
        }

        // Check if we're in a class context
        if (ctx.currentClassNode) {
            // First check current class fields
            for (const auto& field : ctx.currentClassNode->getFields()) {
                if (auto* fieldNode = dynamic_cast<ast::FieldNode*>(field.get())) {
                    if (fieldNode->getName() == name) {
                        if (fieldNode->getIsStatic()) {
                            std::string qualifiedName = ctx.currentClassNode->getClassName() + "::" + name;
                            size_t nameIndex = ctx.program.getConstantPool().addString(qualifiedName);
                            ctx.emitter.emitWithLocation(bytecode::OpCode::GET_STATIC, static_cast<uint64_t>(nameIndex), node);
                            return std::monostate{};
                        } else if (ctx.inInstanceMethod) {
                            size_t thisSlot = ctx.variableTracker.resolveLocal("this",
                                ctx.functionFrameManager.currentFrame().localStartSlot);
                            if (thisSlot != SIZE_MAX) {
                                ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(thisSlot), node);
                                FieldAccessEmitter(ctx).emit(bytecode::OpCode::GET_FIELD, name,
                                                             ctx.currentClassNode->getClassName(), node);
                                return std::monostate{};
                            }
                        }
                        break;
                    }
                }
            }

            // Check parent class hierarchy for inherited fields (recursive search)
            if (ctx.currentClassNode->hasParentClass()) {
                // Walk up the entire inheritance chain. MYT-498: the extends
                // clause keeps its type arguments ("Holder<Engine>"); the
                // parent is registered as Holder.
                auto currentParentDef = types::declaredParentClass(*ctx.env, *ctx.currentClassNode);
                while (currentParentDef) {
                    auto parentField = currentParentDef->getField(name);
                    if (parentField) {
                        if (parentField->isStatic()) {
                            // Access inherited static field using the class where it's defined
                            std::string qualifiedName = currentParentDef->getName() + "::" + name;
                            size_t nameIndex = ctx.program.getConstantPool().addString(qualifiedName);
                            ctx.emitter.emitWithLocation(bytecode::OpCode::GET_STATIC, static_cast<uint64_t>(nameIndex), node);
                            return std::monostate{};
                        } else if (ctx.inInstanceMethod) {
                            // Access inherited instance field through 'this'
                            size_t thisSlot = ctx.variableTracker.resolveLocal("this",
                                ctx.functionFrameManager.currentFrame().localStartSlot);
                            if (thisSlot != SIZE_MAX) {
                                ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, static_cast<uint64_t>(thisSlot), node);
                                FieldAccessEmitter(ctx).emit(bytecode::OpCode::GET_FIELD, name,
                                                             ctx.currentClassNode->getClassName(), node);
                                return std::monostate{};
                            }
                        }
                    }

                    // Move to next parent in the chain
                    currentParentDef = currentParentDef->getParentClass();
                }
            }
        }

        // Global variable lookup - validate
        bool inLambda = ctx.functionFrameManager.isInLambda();

        if (!inLambda) {
            if (!ctx.globalRegistry.exists(name)) {
                // MYT-35: capture visible identifiers so the diagnostic converter
                // can power "did you mean ...?".
                throw errors::UndefinedException(
                    "Variable '" + name + "' is not defined",
                    node->getLocation(),
                    diagnostics::IdentifierEnumerator::visibleIdentifiers(
                        ctx.env.get()));
            }
            bool inScope = ctx.globalRegistry.isInScope(name, ctx.variableTracker.getCurrentScopeDepth());
            if (!inScope) {
                throw errors::UndefinedException(
                    "Variable '" + name + "' is not defined or is out of scope",
                    node->getLocation(),
                    diagnostics::IdentifierEnumerator::visibleIdentifiers(
                        ctx.env.get()));
            }
        }

        size_t nameIndex = ctx.program.getConstantPool().addString(name);
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_VAR, static_cast<uint64_t>(nameIndex), node);

        return std::monostate{};
    }

    value::Value ExpressionCompiler::compileCast(ast::CastExpression* node)
    {
        auto* operand = node->getExpression();
        const std::string target = node->getTargetType()->toString();
        if (dynamic_cast<ast::LambdaNode*>(operand))
        {
            // MYT-744: the cast names the interface the lambda implements.
            ExpectedTypeScope scope(ctx, ExpectedTypeScope::forOwnTarget(ctx, operand, target));
            operand->accept(ctx.visitor);
            return std::monostate{};
        }
        const bool isUpcast = isInterfaceUpcast(operand, target);
        {
            const ExpectedTypeScope scope(ctx, ExpectedTypeScope::forCastOperand(ctx, operand, target));
            operand->accept(ctx.visitor);
        }
        if (!isUpcast)
        {
            emitCast(ctx, target, node);
        }

        return std::monostate{};
    }

    bool ExpressionCompiler::isInterfaceUpcast(ast::ASTNode* operand, const std::string& target) const
    {
        using ::types::TypeConversionUtils;
        const std::string source = TypeConversionUtils::canonicalTypeName(
            TypeConversionUtils::stripNullable(ctx.typeInference.inferExpressionClassName(operand)));
        const std::string wanted = TypeConversionUtils::canonicalTypeName(TypeConversionUtils::stripNullable(target));
        if (!ctx.env->findInterface(TypeConversionUtils::extractBaseTypeName(source)) ||
            isTypeParamInScope(ctx, source))
        {
            return false;
        }
        const std::string wantedBase = TypeConversionUtils::extractBaseTypeName(wanted);
        const auto projected = types::SupertypeProjector(*ctx.env).project(source, wantedBase);
        return wanted == "Object" || (projected && (*projected == wanted || wanted == wantedBase));
    }

    value::Value ExpressionCompiler::compileInstanceOf(ast::InstanceOfExpression* node)
    {
        ElementRead::setTakesNull(node->getExpression(), true);
        node->getExpression()->accept(ctx.visitor);

        // GenericType::toString() emits the canonical parameterized form
        // ("Box<Int>") the runtime reconstruction matches exactly.
        emitInstanceOf(ctx, node->getTargetType()->toString(), node);

        return std::monostate{};
    }
}

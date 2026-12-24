#include "CompoundRead.hpp"
#include <utility>
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../ast/nodes/expressions/IndexAccessNode.hpp"
#include "../../../ast/nodes/expressions/IntegerNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"

namespace vm::compiler::visitors
{
    CompoundRead::CompoundRead(CompilerContext& context, const ast::ASTNode* readNode, Emit emit)
        : ctx(context), read(readNode), emitRead(std::move(emit)), outer(context.compoundRead)
    {
        ctx.compoundRead = this;
    }

    CompoundRead::~CompoundRead()
    {
        ctx.compoundRead = outer;
    }

    bool CompoundRead::needed(ast::ASTNode* read)
    {
        return read && !isRepeatable(read);
    }

    bool CompoundRead::emitFor(const CompilerContext& ctx, const ast::ASTNode* node)
    {
        if (!ctx.compoundRead || ctx.compoundRead->read != node)
        {
            return false;
        }
        ctx.compoundRead->emitRead();
        return true;
    }

    bool CompoundRead::isRepeatable(ast::ASTNode* node)
    {
        if (const auto* member = dynamic_cast<ast::MemberAccessNode*>(node))
        {
            return isRepeatable(member->getObject());
        }
        if (const auto* element = dynamic_cast<ast::IndexAccessNode*>(node))
        {
            return isRepeatable(element->getCollection()) && isRepeatable(element->getIndex());
        }
        if (const auto* operation = dynamic_cast<ast::BinaryOpNode*>(node))
        {
            return isArithmetic(operation->getOperator()) && isRepeatable(operation->getLeft()) &&
                   isRepeatable(operation->getRight());
        }
        return dynamic_cast<ast::VariableNode*>(node) || dynamic_cast<ast::IntegerNode*>(node);
    }

    bool CompoundRead::isArithmetic(token::TokenType op)
    {
        return op == token::TokenType::PLUS || op == token::TokenType::MINUS || op == token::TokenType::MULTIPLY ||
               op == token::TokenType::DIVIDE || op == token::TokenType::MODULO;
    }
}

#include "IndexAssignmentNode.hpp"
#include "../expressions/BinaryExpNode.hpp"
#include "../expressions/IndexAccessNode.hpp"

namespace ast::nodes::statements
{
    IndexAssignmentNode::IndexAssignmentNode(std::shared_ptr<ASTNode> obj, std::shared_ptr<ASTNode> idx,
                                             std::shared_ptr<ASTNode> val, const SourceLocation& loc)
        : ASTNode(loc), object(std::move(obj)), index(std::move(idx)), value(std::move(val))
    {
    }

    std::unique_ptr<IndexAssignmentNode> IndexAssignmentNode::compound(
        std::shared_ptr<ASTNode> obj, std::shared_ptr<ASTNode> idx, token::TokenType op,
        std::unique_ptr<ASTNode> right, const SourceLocation& loc)
    {
        auto read = std::make_unique<expressions::IndexAccessNode>(obj, idx, loc);
        std::shared_ptr<ASTNode> val = std::make_shared<expressions::BinaryExpNode>(
            std::move(read), op, std::move(right), loc);
        return std::make_unique<IndexAssignmentNode>(std::move(obj), std::move(idx), std::move(val), loc);
    }

    ASTNode* IndexAssignmentNode::getCompoundRead() const
    {
        const auto* operation = dynamic_cast<const expressions::BinaryExpNode*>(value.get());
        auto* read = operation ? dynamic_cast<expressions::IndexAccessNode*>(operation->getLeft()) : nullptr;
        return read && read->getCollection() == object.get() && read->getIndex() == index.get() ? read : nullptr;
    }

    ASTNode* IndexAssignmentNode::getWrittenValue() const
    {
        return getCompoundRead() ? static_cast<const expressions::BinaryExpNode*>(value.get())->getRight() : value.get();
    }

    ASTNode* IndexAssignmentNode::getObject() const noexcept
    {
        return object.get();
    }

    ASTNode* IndexAssignmentNode::getIndex() const noexcept
    {
        return index.get();
    }

    ASTNode* IndexAssignmentNode::getValue() const noexcept
    {
        return value.get();
    }

    std::shared_ptr<ASTNode> IndexAssignmentNode::getObjectShared() const
    {
        return object;
    }

    std::shared_ptr<ASTNode> IndexAssignmentNode::getIndexShared() const
    {
        return index;
    }

    std::shared_ptr<ASTNode> IndexAssignmentNode::getValueShared() const
    {
        return value;
    }

    void IndexAssignmentNode::setObject(std::shared_ptr<ASTNode> obj)
    {
        object = std::move(obj);
    }

    void IndexAssignmentNode::setIndex(std::shared_ptr<ASTNode> idx)
    {
        index = std::move(idx);
    }

    void IndexAssignmentNode::setValue(std::shared_ptr<ASTNode> val)
    {
        value = std::move(val);
    }

    Value IndexAssignmentNode::accept(ASTVisitor<Value>& visitor)
    {
        return visitor.visitIndexAssignmentNode(this);
    }

    std::unique_ptr<ASTNode> IndexAssignmentNode::clone() const
    {
        std::shared_ptr<ASTNode> clonedObject = object ? std::shared_ptr<ASTNode>(object->clone()) : nullptr;
        std::shared_ptr<ASTNode> clonedIndex = index ? std::shared_ptr<ASTNode>(index->clone()) : nullptr;
        if (getCompoundRead())
        {
            const auto* operation = static_cast<const expressions::BinaryExpNode*>(value.get());
            return compound(clonedObject, clonedIndex, operation->getOperator(), operation->getRight()->clone(), location);
        }
        std::shared_ptr<ASTNode> clonedValue = value ? std::shared_ptr<ASTNode>(value->clone()) : nullptr;

        return std::make_unique<IndexAssignmentNode>(clonedObject, clonedIndex, clonedValue, location);
    }
}
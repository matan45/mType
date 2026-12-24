#include "IndexAccessNode.hpp"

namespace ast::nodes::expressions
{
    IndexAccessNode::IndexAccessNode(std::shared_ptr<ASTNode> collection, std::shared_ptr<ASTNode> index, const SourceLocation& loc)
        : ASTNode(loc), collection(std::move(collection)), index(std::move(index)) {}

    ASTNode* IndexAccessNode::getCollection() const
    {
        return collection.get();
    }

    ASTNode* IndexAccessNode::getIndex() const
    {
        return index.get();
    }

    std::shared_ptr<ASTNode> IndexAccessNode::getCollectionShared() const
    {
        return collection;
    }

    std::shared_ptr<ASTNode> IndexAccessNode::getIndexShared() const
    {
        return index;
    }

    Value IndexAccessNode::accept(ASTVisitor<Value>& visitor)
    {
        return visitor.visitIndexAccessNode(this);
    }

    std::unique_ptr<ASTNode> IndexAccessNode::clone() const
    {
        auto clonedCollection = collection ? collection->clone() : nullptr;
        auto clonedIndex = index ? index->clone() : nullptr;
        return std::make_unique<IndexAccessNode>(
            std::move(clonedCollection),
            std::move(clonedIndex),
            location
        );
    }
}
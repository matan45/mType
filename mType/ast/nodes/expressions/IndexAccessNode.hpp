#pragma once
#include "../../ASTNode.hpp"
#include <memory>

namespace ast::nodes::expressions
{
    class IndexAccessNode : public ASTNode
    {
    private:
        // Shared with the assignment that this access is the target of.
        std::shared_ptr<ASTNode> collection;
        std::shared_ptr<ASTNode> index;

    public:
        explicit IndexAccessNode(std::shared_ptr<ASTNode> collection, std::shared_ptr<ASTNode> index, const SourceLocation& loc = SourceLocation());

        ASTNode* getCollection() const;
        ASTNode* getIndex() const;
        [[nodiscard]] std::shared_ptr<ASTNode> getCollectionShared() const;
        [[nodiscard]] std::shared_ptr<ASTNode> getIndexShared() const;

        Value accept(ASTVisitor<Value>& visitor) override;
        std::unique_ptr<ASTNode> clone() const override;
    };
}
#pragma once
#include "../../ASTNode.hpp"
#include "../../../token/TokenType.hpp"
#include <memory>

namespace ast::nodes::statements
{
    class IndexAssignmentNode : public ASTNode
    {
    private:
        std::shared_ptr<ASTNode> object;
        std::shared_ptr<ASTNode> index;
        std::shared_ptr<ASTNode> value;

    public:
        explicit IndexAssignmentNode(std::shared_ptr<ASTNode> obj, std::shared_ptr<ASTNode> idx, std::shared_ptr<ASTNode> val,
                             const SourceLocation& loc = SourceLocation());

        // `object[index] op= right`: the value is `object[index] op right`, and its read shares the
        // target's nodes, so that the compiler can evaluate the target once.
        static std::unique_ptr<IndexAssignmentNode> compound(std::shared_ptr<ASTNode> obj, std::shared_ptr<ASTNode> idx,
                                                             token::TokenType op, std::unique_ptr<ASTNode> right,
                                                             const SourceLocation& loc);

        // The read of the target in the value of a compound assignment; null for a plain assignment.
        [[nodiscard]] ASTNode* getCompoundRead() const;
        // The right side as written: `v` of `a[i] = v` and of `a[i] op= v`.
        [[nodiscard]] ASTNode* getWrittenValue() const;

        // For code that just needs to read
        [[nodiscard]] ASTNode* getObject() const noexcept;
        [[nodiscard]] ASTNode* getIndex() const noexcept;
        [[nodiscard]] ASTNode* getValue() const noexcept;

        // Safe getters - return shared_ptr
        [[nodiscard]] std::shared_ptr<ASTNode> getObjectShared() const;
        [[nodiscard]] std::shared_ptr<ASTNode> getIndexShared() const;
        [[nodiscard]] std::shared_ptr<ASTNode> getValueShared() const;

        void setObject(std::shared_ptr<ASTNode> obj);
        void setIndex(std::shared_ptr<ASTNode> idx);
        void setValue(std::shared_ptr<ASTNode> val);

        Value accept(ASTVisitor<Value>& visitor) override;
        std::unique_ptr<ASTNode> clone() const override;
    };
}
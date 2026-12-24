#pragma once
#include "../../ASTNode.hpp"
#include "../../../token/TokenType.hpp"
#include <string>
#include <memory>

namespace ast::nodes::statements
{
    class MemberAssignmentNode : public ASTNode
    {
    private:
        std::shared_ptr<ASTNode> object;
        std::string memberName;
        std::shared_ptr<ASTNode> value;
        bool isSafe; // For obj?.member = value safe-navigation assignment

    public:
        // Constructor accepting shared_ptr
        explicit MemberAssignmentNode(std::shared_ptr<ASTNode> obj, const std::string& member, std::shared_ptr<ASTNode> val,
                             const SourceLocation& loc = SourceLocation(), bool safe = false);

        // Constructor accepting unique_ptr for backward compatibility
        explicit MemberAssignmentNode(std::unique_ptr<ASTNode> obj, const std::string& member, std::unique_ptr<ASTNode> val,
                             const SourceLocation& loc = SourceLocation(), bool safe = false);

        // `object.member op= right`: the value is `object.member op right`, and its read shares the
        // target's object, so that the compiler can evaluate it once.
        static std::unique_ptr<MemberAssignmentNode> compound(std::shared_ptr<ASTNode> obj, const std::string& member,
                                                              token::TokenType op, std::unique_ptr<ASTNode> right,
                                                              const SourceLocation& loc);

        // The read of the target in the value of a compound assignment; null for a plain assignment.
        [[nodiscard]] ASTNode* getCompoundRead() const;
        // The right side as written: `v` of `o.f = v` and of `o.f op= v`.
        [[nodiscard]] ASTNode* getWrittenValue() const;

        // For code that just needs to read
        [[nodiscard]] ASTNode* getObject() const noexcept;
        const std::string& getMemberName() const;
        [[nodiscard]] ASTNode* getValue() const noexcept;
        bool getIsSafe() const;

        // Safe getters - return shared_ptr
        [[nodiscard]] std::shared_ptr<ASTNode> getObjectShared() const;
        [[nodiscard]] std::shared_ptr<ASTNode> getValueShared() const;

        void setObject(std::shared_ptr<ASTNode> obj);
        void setMemberName(const std::string& member);
        void setValue(std::shared_ptr<ASTNode> val);

        Value accept(ASTVisitor<Value>& visitor) override;
        std::unique_ptr<ASTNode> clone() const override;
    };
}

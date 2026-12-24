#include "MemberAssignmentNode.hpp"
#include "../classes/MemberAccessNode.hpp"
#include "../expressions/BinaryExpNode.hpp"

namespace ast::nodes::statements
{
    MemberAssignmentNode::MemberAssignmentNode(std::shared_ptr<ASTNode> obj, const std::string& member,
                                               std::shared_ptr<ASTNode> val, const SourceLocation& loc, bool safe)
        : ASTNode(loc), object(std::move(obj)), memberName(member), value(std::move(val)), isSafe(safe)
    {
    }

    MemberAssignmentNode::MemberAssignmentNode(std::unique_ptr<ASTNode> obj, const std::string& member,
                                               std::unique_ptr<ASTNode> val, const SourceLocation& loc, bool safe)
        : ASTNode(loc), object(std::move(obj)), memberName(member), value(std::move(val)), isSafe(safe)
    {
    }

    std::unique_ptr<MemberAssignmentNode> MemberAssignmentNode::compound(
        std::shared_ptr<ASTNode> obj, const std::string& member, token::TokenType op,
        std::unique_ptr<ASTNode> right, const SourceLocation& loc)
    {
        auto read = std::make_unique<classes::MemberAccessNode>(obj, member, /*isStatic*/ false, loc);
        std::shared_ptr<ASTNode> val = std::make_shared<expressions::BinaryExpNode>(
            std::move(read), op, std::move(right), loc);
        return std::make_unique<MemberAssignmentNode>(std::move(obj), member, std::move(val), loc);
    }

    ASTNode* MemberAssignmentNode::getCompoundRead() const
    {
        const auto* operation = dynamic_cast<const expressions::BinaryExpNode*>(value.get());
        auto* read = operation ? dynamic_cast<classes::MemberAccessNode*>(operation->getLeft()) : nullptr;
        return read && read->getObject() == object.get() && read->getMemberName() == memberName ? read : nullptr;
    }

    ASTNode* MemberAssignmentNode::getWrittenValue() const
    {
        return getCompoundRead() ? static_cast<const expressions::BinaryExpNode*>(value.get())->getRight() : value.get();
    }

    ASTNode* MemberAssignmentNode::getObject() const noexcept
    {
        return object.get();
    }

    const std::string& MemberAssignmentNode::getMemberName() const
    {
        return memberName;
    }

    ASTNode* MemberAssignmentNode::getValue() const noexcept
    {
        return value.get();
    }

    bool MemberAssignmentNode::getIsSafe() const
    {
        return isSafe;
    }

    std::shared_ptr<ASTNode> MemberAssignmentNode::getObjectShared() const
    {
        return object;
    }

    std::shared_ptr<ASTNode> MemberAssignmentNode::getValueShared() const
    {
        return value;
    }

    void MemberAssignmentNode::setObject(std::shared_ptr<ASTNode> obj)
    {
        object = std::move(obj);
    }

    void MemberAssignmentNode::setMemberName(const std::string& member)
    {
        memberName = member;
    }

    void MemberAssignmentNode::setValue(std::shared_ptr<ASTNode> val)
    {
        value = std::move(val);
    }

    Value MemberAssignmentNode::accept(ASTVisitor<Value>& visitor)
    {
        return visitor.visitMemberAssignmentNode(this);
    }

    std::unique_ptr<ASTNode> MemberAssignmentNode::clone() const
    {
        std::shared_ptr<ASTNode> clonedObject = object ? std::shared_ptr<ASTNode>(object->clone()) : nullptr;
        if (getCompoundRead())
        {
            const auto* operation = static_cast<const expressions::BinaryExpNode*>(value.get());
            return compound(clonedObject, memberName, operation->getOperator(), operation->getRight()->clone(), location);
        }
        std::shared_ptr<ASTNode> clonedValue = value ? std::shared_ptr<ASTNode>(value->clone()) : nullptr;

        return std::make_unique<MemberAssignmentNode>(clonedObject, memberName, clonedValue, location, isSafe);
    }
}

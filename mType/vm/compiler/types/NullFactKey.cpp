#include "NullFactKey.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"

namespace vm::compiler::types
{
    std::optional<std::string> NullFactKey::of(ast::ASTNode* node)
    {
        if (auto* variable = dynamic_cast<ast::VariableNode*>(node))
        {
            const std::string& name = variable->getName();
            if (name.empty() || name.find("::") != std::string::npos)
            {
                return std::nullopt;
            }
            return name;
        }
        if (auto* member = dynamic_cast<ast::MemberAccessNode*>(node))
        {
            if (member->getIsStaticAccess())
            {
                return std::nullopt;
            }
            return ofMember(member->getObject(), member->getMemberName(), member->getIsSafe());
        }
        if (auto* superField = dynamic_cast<ast::SuperMemberAccessNode*>(node))
        {
            return ofSuperField(superField->getMemberName());
        }
        return std::nullopt;
    }

    std::string NullFactKey::ofSuperField(const std::string& member)
    {
        return "super." + member;
    }

    std::optional<std::string> NullFactKey::ofMember(ast::ASTNode* object, const std::string& member, bool safe)
    {
        if (safe)
        {
            return std::nullopt;
        }
        auto root = of(object);
        if (!root)
        {
            return std::nullopt;
        }
        return *root + "." + member;
    }
}

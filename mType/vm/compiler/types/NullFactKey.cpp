#include "NullFactKey.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../ast/utils/AstChildren.hpp"

namespace vm::compiler::types
{
    namespace
    {
        std::optional<std::string> memberKey(const std::optional<std::string>& object, const std::string& member)
        {
            return object ? std::make_optional(*object + "." + member) : std::nullopt;
        }

        std::optional<std::string> spell(ast::ASTNode* node, bool throughSafe)
        {
            if (auto* variable = dynamic_cast<ast::VariableNode*>(node))
            {
                const std::string& name = variable->getName();
                return name.empty() ? std::nullopt : std::make_optional(name);
            }
            if (auto* member = dynamic_cast<ast::MemberAccessNode*>(node))
            {
                if (member->getIsSafe() && !throughSafe)
                {
                    return std::nullopt;
                }
                const auto object = spell(member->getObject(), throughSafe);
                return member->getIsStaticAccess() && object
                    ? std::make_optional(*object + "::" + member->getMemberName())
                    : memberKey(object, member->getMemberName());
            }
            if (auto* superField = dynamic_cast<ast::SuperMemberAccessNode*>(node))
            {
                return NullFactKey::ofSuperField(superField->getMemberName());
            }
            return std::nullopt;
        }

        std::optional<std::string> assignedTarget(ast::ASTNode* assignment)
        {
            if (auto* variable = dynamic_cast<ast::AssignmentNode*>(assignment))
            {
                const bool isDeclaration = variable->getVariableType() != value::ValueType::VOID;
                return isDeclaration ? std::nullopt : std::make_optional(variable->getVariableName());
            }
            if (auto* member = dynamic_cast<ast::MemberAssignmentNode*>(assignment))
            {
                return memberKey(spell(member->getObject(), /*throughSafe=*/true), member->getMemberName());
            }
            if (auto* superField = dynamic_cast<ast::SuperMemberAssignmentNode*>(assignment))
            {
                return NullFactKey::ofSuperField(superField->getMemberName());
            }
            return std::nullopt;
        }

        // Whether `node` assigns `path` or what it starts from.
        bool assigns(ast::ASTNode* node, const std::string& path)
        {
            const auto target = assignedTarget(node);
            bool found = target && NullFactKey::mayBeBelow(path, *target);
            ast::utils::AstChildren::forEach(node, [&](ast::ASTNode* part) { found = found || assigns(part, path); });
            return found;
        }
    }

    std::optional<std::string> NullFactKey::of(ast::ASTNode* node)
    {
        return spell(node, /*throughSafe=*/false);
    }

    std::optional<std::string> NullFactKey::throughSafe(ast::ASTNode* node)
    {
        return spell(node, /*throughSafe=*/true);
    }

    std::optional<std::string> NullFactKey::ofAssigned(ast::ASTNode* assignment)
    {
        // `a.f = (a = b)` stores into the object that a was, not into a.f.
        auto* member = dynamic_cast<ast::MemberAssignmentNode*>(assignment);
        const auto object = member ? throughSafe(member->getObject()) : std::nullopt;
        return object && assigns(member->getValue(), *object) ? std::nullopt : assignedTarget(assignment);
    }

    std::optional<std::string> NullFactKey::ofValue(ast::ASTNode* node)
    {
        const auto assigned = ofAssigned(node);
        return assigned ? assigned : of(node);
    }

    std::string NullFactKey::rootName(const std::string& key)
    {
        return key.substr(0, key.find_first_of("#."));
    }

    bool NullFactKey::mayBeBelow(const std::string& key, const std::string& assigned)
    {
        const auto fromField = [](const std::string& path) {
            const size_t scope = path.rfind("::");
            const size_t start = path.starts_with("this.") ? 5 : scope == std::string::npos ? 0 : scope + 2;
            return path.substr(start);
        };
        const std::string read = fromField(key);
        const std::string stored = fromField(assigned);
        return read == stored || read.starts_with(stored + ".");
    }

    std::string NullFactKey::ofSuperField(const std::string& member)
    {
        return "super." + member;
    }
}

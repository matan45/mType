#include "MemberAtCursor.hpp"

#include "AstPositionIndex.hpp"
#include "ReceiverTypeResolver.hpp"
#include "TypeHierarchy.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/environment/Environment.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        MemberTarget superTarget(const std::shared_ptr<environment::Environment>& environment,
                                 const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
                                 int line, int col, const std::string& word)
        {
            MemberTarget target;
            target.name = word;
            target.fromSuper = true;
            if (const auto* cls = findEnclosingClass(roots, line, col); cls && environment) {
                target.receiverType = TypeHierarchy(*environment).superTypeOf(cls->getClassName());
            }
            return target;
        }
    }

    std::optional<MemberTarget> memberAtCursor(
        const std::shared_ptr<environment::Environment>& environment,
        const std::vector<std::unique_ptr<ast::ASTNode>>& roots,
        int line, int col,
        const std::string& word)
    {
        if (word.empty()) return std::nullopt;
        const ReceiverTypeResolver resolver(environment, &roots, line, col);

        if (const auto* call = findMethodCallAt(roots, line, col, word)) {
            std::string type = resolver.resolveTypeName(call->getObject());
            if (type.empty()) return std::nullopt;
            return MemberTarget{std::move(type), word, call->getIsStaticCall(), false, false};
        }
        if (const auto* access = findMemberAccessAt(roots, line, col, word)) {
            std::string type = resolver.resolveTypeName(access->getObject());
            if (type.empty()) return std::nullopt;
            return MemberTarget{std::move(type), word, access->getIsStaticAccess(), true, false};
        }
        if (findSuperMethodCallAt(roots, line, col, word)) {
            return superTarget(environment, roots, line, col, word);
        }
        return std::nullopt;
    }

    std::string declaringOwner(const TypeHierarchy& hierarchy, const MemberTarget& target)
    {
        if (target.receiverType.empty()) return {};
        if (target.isField) {
            const auto first = target.isStatic ? MemberScope::Static : MemberScope::Instance;
            const auto second = target.isStatic ? MemberScope::Instance : MemberScope::Static;
            for (const auto scope : {first, second}) {
                if (auto field = hierarchy.fieldNamed(target.receiverType, target.name, scope)) {
                    return field->owner;
                }
            }
        }
        return hierarchy.declaringTypeOf(target.receiverType, target.name);
    }
}

#include "MemberVisibility.hpp"

#include "../../analysis/TypeHierarchy.hpp"

#include "../../../../mType/ast/AccessRule.hpp"
#include "../../../../mType/environment/registry/ClassDefinition.hpp"

namespace mtype::lsp::internal
{
    AccessContext makeAccessContext(const analysis::TypeHierarchy& hierarchy,
                                    const std::string& enclosingClass)
    {
        AccessContext context{enclosingClass, {}};
        if (enclosingClass.empty()) return context;
        context.lineage.insert(enclosingClass);
        hierarchy.forEachClass(enclosingClass, [&](const analysis::ClassLink& link) {
            context.lineage.insert(link.cls->getName());
            return true;
        });
        return context;
    }

    bool isAccessible(ast::AccessModifier access, const std::string& owner,
                      const AccessContext& context)
    {
        const bool isSameClass = !context.enclosingClass.empty() && context.enclosingClass == owner;
        return ast::isAccessAllowed(access, isSameClass, context.lineage.count(owner) > 0);
    }
}

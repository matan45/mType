#include "MemberVisibility.hpp"

#include "../../analysis/TypeHierarchy.hpp"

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
        switch (access) {
            case ast::AccessModifier::PUBLIC:
                return true;
            case ast::AccessModifier::PROTECTED:
                return context.lineage.count(owner) > 0;
            case ast::AccessModifier::PRIVATE:
            default:
                return !context.enclosingClass.empty() && context.enclosingClass == owner;
        }
    }
}
